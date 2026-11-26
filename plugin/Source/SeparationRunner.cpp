#include "SeparationRunner.h"

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <vector>

extern char** environ;

namespace stemsplitter
{

SeparationRunner::SeparationRunner()
    : juce::Thread("StemSeparationRunner")
{
}

SeparationRunner::~SeparationRunner()
{
    cancel();
    stopThread(3000);
}

juce::File SeparationRunner::resolvePythonBinary()
{
    juce::File configured(STEM_SPLITTER_PYTHON_BIN);
    if (configured.existsAsFile())
        return configured;
    return juce::File("/usr/bin/python3");
}

juce::File SeparationRunner::resolveWorkerScript()
{
    // 1. Inside the AU/VST3/App bundle: Contents/Resources/worker/stem_worker.py
    const auto execFile = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    const auto bundled = execFile.getParentDirectory().getParentDirectory()
                             .getChildFile("Resources/worker/stem_worker.py");
    if (bundled.existsAsFile())
        return bundled;

    // 2. Development workspace fallback
    const auto devPath = juce::File(STEM_SPLITTER_WORKER_DIR).getChildFile("stem_worker.py");
    if (devPath.existsAsFile())
        return devPath;

    return bundled;
}

juce::File SeparationRunner::resolveModelsDirectory()
{
    juce::File configured(STEM_SPLITTER_MODELS_DIR);
    if (configured.isDirectory())
        return configured;
    configured.createDirectory();
    return configured;
}

void SeparationRunner::startSeparation(const SeparationRequest& request, ProgressCallback callback)
{
    cancel();
    stopThread(3000);

    {
        std::lock_guard<std::mutex> lock(stateMutex);
        currentRequest = request;
        progressCallback = std::move(callback);
    }

    cancelRequested.store(false, std::memory_order_release);
    runningFlag.store(true, std::memory_order_release);
    startThread(juce::Thread::Priority::normal);
}

void SeparationRunner::cancel()
{
    cancelRequested.store(true, std::memory_order_release);
    signalThreadShouldExit();
    terminateChildProcess();
}

void SeparationRunner::terminateChildProcess()
{
    const int pid = activeChildPid.load(std::memory_order_acquire);
    if (pid > 0)
    {
        ::kill(pid, SIGTERM);
    }
}

void SeparationRunner::dispatchProgress(const SeparationProgress& p)
{
    ProgressCallback cb;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        cb = progressCallback;
    }

    if (cb)
    {
        juce::MessageManager::callAsync([cb = std::move(cb), p]()
        {
            cb(p);
        });
    }
}

void SeparationRunner::run()
{
    SeparationRequest req;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        req = currentRequest;
    }

    const auto pythonBin = resolvePythonBinary();
    const auto workerScript = resolveWorkerScript();
    const auto modelsDir = req.modelsDir.exists() ? req.modelsDir : resolveModelsDirectory();

    if (!pythonBin.existsAsFile())
    {
        runningFlag.store(false, std::memory_order_release);
        dispatchProgress({ "error", 0, juce::String::fromUTF8("Python venv_sep não encontrado: ") + pythonBin.getFullPathName(), {}, {}, {}, false });
        return;
    }

    if (!workerScript.existsAsFile())
    {
        runningFlag.store(false, std::memory_order_release);
        dispatchProgress({ "error", 0, juce::String::fromUTF8("Script stem_worker.py não encontrado."), {}, {}, {}, false });
        return;
    }

    const bool isModelDownload = req.downloadModelId.isNotEmpty();

    if (!isModelDownload && req.stemIds.isEmpty())
    {
        runningFlag.store(false, std::memory_order_release);
        dispatchProgress({ "error", 0, juce::String::fromUTF8("Nenhum stem selecionado."), {}, {}, {}, false });
        return;
    }

    int stdoutPipe[2] = { -1, -1 };
    if (::pipe(stdoutPipe) != 0)
    {
        runningFlag.store(false, std::memory_order_release);
        dispatchProgress({ "error", 0, juce::String::fromUTF8("Falha ao criar pipe de comunicação com worker."), {}, {}, {}, false });
        return;
    }

    const auto logFile = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                             .getChildFile(isModelDownload ? "Library/Logs/StemSplitter_Download.log"
                                                           : "Library/Logs/StemSplitter.log");
    logFile.getParentDirectory().createDirectory();
    const std::string logPathStr = logFile.getFullPathName().toStdString();

    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addclose(&actions, stdoutPipe[0]);
    posix_spawn_file_actions_adddup2(&actions, stdoutPipe[1], STDOUT_FILENO);
    posix_spawn_file_actions_addclose(&actions, stdoutPipe[1]);

    // Write stderr diagnostics to ~/Library/Logs/StemSplitter*.log instead of blocking pipes
    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, logPathStr.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);

    std::vector<std::string> argStorage = {
        pythonBin.getFullPathName().toStdString(),
        "-B",
        "-u",
        workerScript.getFullPathName().toStdString(),
    };

    if (isModelDownload)
    {
        argStorage.push_back("--download-model");
        argStorage.push_back(req.downloadModelId.toStdString());
        argStorage.push_back("--models-dir");
        argStorage.push_back(modelsDir.getFullPathName().toStdString());
    }
    else
    {
        const auto stemsArg = req.stemIds.joinIntoString(",");
        argStorage.push_back("--audio");
        argStorage.push_back(req.audioFile.getFullPathName().toStdString());
        argStorage.push_back("--stems");
        argStorage.push_back(stemsArg.toStdString());
        argStorage.push_back("--overlap");
        argStorage.push_back(std::to_string(req.overlap));
        argStorage.push_back("--cache-dir");
        argStorage.push_back(req.cacheDir.getFullPathName().toStdString());
        argStorage.push_back("--models-dir");
        argStorage.push_back(modelsDir.getFullPathName().toStdString());
    }

    std::vector<char*> argv;
    argv.reserve(argStorage.size() + 1);
    for (auto& s : argStorage)
        argv.push_back(s.data());
    argv.push_back(nullptr);

    pid_t childPid = -1;
    const int spawnStatus = ::posix_spawn(&childPid, argStorage[0].c_str(), &actions, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    ::close(stdoutPipe[1]);

    if (spawnStatus != 0 || childPid <= 0)
    {
        ::close(stdoutPipe[0]);
        runningFlag.store(false, std::memory_order_release);
        dispatchProgress({ "error", 0, juce::String::fromUTF8("Falha ao iniciar processo Python de separação."), {}, {}, {}, false });
        return;
    }

    activeChildPid.store(static_cast<int>(childPid), std::memory_order_release);

    const int flags = ::fcntl(stdoutPipe[0], F_GETFL, 0);
    ::fcntl(stdoutPipe[0], F_SETFL, flags | O_NONBLOCK);

    std::string lineBuffer;
    char readBuf[4096];
    bool receivedTerminalEvent = false;

    while (!threadShouldExit() && !cancelRequested.load(std::memory_order_acquire))
    {
        struct pollfd pfd {};
        pfd.fd = stdoutPipe[0];
        pfd.events = POLLIN | POLLHUP | POLLERR;

        const int ready = ::poll(&pfd, 1, 100);
        if (ready > 0)
        {
            const ssize_t n = ::read(stdoutPipe[0], readBuf, sizeof(readBuf));
            if (n > 0)
            {
                lineBuffer.append(readBuf, static_cast<size_t>(n));
                size_t nlPos = 0;
                while ((nlPos = lineBuffer.find('\n')) != std::string::npos)
                {
                    std::string line = lineBuffer.substr(0, nlPos);
                    lineBuffer.erase(0, nlPos + 1);
                    if (line.empty())
                        continue;

                    const auto parsed = juce::JSON::parse(juce::String::fromUTF8(line.c_str()));
                    if (auto* obj = parsed.getDynamicObject())
                    {
                        SeparationProgress p;
                        p.stage = obj->getProperty("stage").toString();
                        p.progress = static_cast<int>(obj->getProperty("progress"));
                        p.message = obj->getProperty("message").toString();
                        p.outputWav = obj->getProperty("output_wav").toString();
                        const auto wavsProp = obj->getProperty("output_wavs");
                        if (auto* arr = wavsProp.getArray())
                        {
                            for (const auto& item : *arr)
                            {
                                const auto s = item.toString();
                                if (s.isNotEmpty())
                                    p.outputWavs.add(s);
                            }
                        }
                        if (p.outputWavs.isEmpty() && p.outputWav.isNotEmpty())
                            p.outputWavs.add(p.outputWav);
                        p.engine = obj->getProperty("engine").toString();
                        p.cached = static_cast<bool>(obj->getProperty("cached"));

                        if (p.stage == "done" || p.stage == "cached" || p.stage == "error")
                            receivedTerminalEvent = true;

                        dispatchProgress(p);
                    }
                }
            }
            else if (n == 0)
            {
                break; // EOF
            }
        }
    }

    ::close(stdoutPipe[0]);

    if (cancelRequested.load(std::memory_order_acquire) || threadShouldExit())
    {
        ::kill(childPid, SIGTERM);
        int status = 0;
        for (int i = 0; i < 10; ++i)
        {
            if (::waitpid(childPid, &status, WNOHANG) != 0)
                break;
            juce::Thread::sleep(50);
        }
        if (::waitpid(childPid, &status, WNOHANG) == 0)
        {
            ::kill(childPid, SIGKILL);
            ::waitpid(childPid, &status, 0);
        }
        activeChildPid.store(-1, std::memory_order_release);
        runningFlag.store(false, std::memory_order_release);
        dispatchProgress({ "cancelled", 0, juce::String::fromUTF8("Separação cancelada."), {}, {}, {}, false });
        return;
    }

    int exitStatus = 0;
    ::waitpid(childPid, &exitStatus, 0);
    activeChildPid.store(-1, std::memory_order_release);
    runningFlag.store(false, std::memory_order_release);

    if (!receivedTerminalEvent)
    {
        dispatchProgress({ "error", 0, juce::String::fromUTF8("Worker encerrou inesperadamente (código ") + juce::String(WEXITSTATUS(exitStatus)) + ").", {}, {}, {}, false });
    }
}

} // namespace stemsplitter
