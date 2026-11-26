#include "LogicProjectScanner.h"

#import <ApplicationServices/ApplicationServices.h>
#import <Cocoa/Cocoa.h>
#import <Foundation/Foundation.h>

#include <algorithm>
#include <memory>
#include <set>

namespace stemsplitter
{

namespace
{

bool isSupportedAudioExtension(const juce::File& f)
{
    const auto ext = f.getFileExtension().toLowerCase();
    return ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".caf"
        || ext == ".mp3" || ext == ".flac" || ext == ".m4a";
}

juce::String stripLogicWindowSuffix(const juce::String& title)
{
    auto clean = title.trim();
    // Logic Pro titles are typically "Project Name - Tracks", "Project Name - Mixer", etc.
    const int dashIdx = clean.indexOf(" - ");
    if (dashIdx > 0)
        clean = clean.substring(0, dashIdx).trim();
    if (clean.endsWithIgnoreCase(".logicx"))
        clean = clean.dropLastCharacters(7);
    return clean;
}

bool isHostedInLogicPro()
{
    NSString* bundleId = [[NSBundle mainBundle] bundleIdentifier];
    return bundleId != nil && [bundleId isEqualToString:@"com.apple.logic10"];
}

juce::String extractActiveLogicWindowProjectTitle()
{
    @autoreleasepool
    {
        if (isHostedInLogicPro())
        {
            NSArray<NSWindow*>* windows = [NSApp orderedWindows];
            for (NSWindow* win in windows)
            {
                if (![win isVisible])
                    continue;

                NSURL* repUrl = [win representedURL];
                if (repUrl != nil && [repUrl isFileURL])
                {
                    NSString* path = [repUrl path];
                    if (path != nil && [[path lowercaseString] hasSuffix:@".logicx"])
                        return juce::String::fromUTF8([path UTF8String]);
                }

                NSString* title = [win title];
                if (title != nil && [title length] > 0)
                {
                    auto juceTitle = juce::String::fromUTF8([title UTF8String]);
                    if (juceTitle.contains(" - "))
                        return stripLogicWindowSuffix(juceTitle);
                }
            }
        }
    }
    return {};
}

juce::File readLogicDefaultDir3()
{
    @autoreleasepool
    {
        NSUserDefaults* logicDefaults = [[NSUserDefaults alloc] initWithSuiteName:@"com.apple.logic10"];
        NSString* dirStr = [logicDefaults stringForKey:@"DefaultDir3"];
        if (dirStr != nil && [dirStr length] > 0)
        {
            NSString* expanded = [dirStr stringByExpandingTildeInPath];
            juce::File f(juce::String::fromUTF8([expanded UTF8String]));
            if (f.isDirectory())
                return f;
        }
    }
    return {};
}

LogicProjectInfo makeProjectInfo(const juce::File& f)
{
    LogicProjectInfo info;
    info.root = f;
    info.isPackage = f.getFileExtension().equalsIgnoreCase(".logicx");
    info.name = info.isPackage ? f.getFileNameWithoutExtension() : f.getFileName();
    info.lastModifiedMs = f.getLastModificationTime().toMilliseconds();
    return info;
}

void collectAudioFromDirectory(const juce::File& dir,
                               const juce::String& label,
                               int maxDepth,
                               std::set<juce::String>& seenPaths,
                               std::vector<LogicAudioFileInfo>& out,
                               juce::AudioFormatManager& formatManager)
{
    if (!dir.isDirectory() || maxDepth < 0)
        return;

    juce::Array<juce::File> entries;
    dir.findChildFiles(entries, juce::File::findFilesAndDirectories, false);

    for (const auto& entry : entries)
    {
        const auto name = entry.getFileName();
        if (name.startsWithChar('.'))
            continue;

        if (entry.isDirectory())
        {
            if (name == "StemSplitter_Cache" || name == "Alternatives" || name == "Undo Data.nosync"
                || name == "Freeze Files" || name == "Fade Files.nosync" || name == "Project File Backups")
                continue;

            if (maxDepth > 0 && !entry.getFileExtension().equalsIgnoreCase(".logicx"))
                collectAudioFromDirectory(entry, name, maxDepth - 1, seenPaths, out, formatManager);
            continue;
        }

        if (!isSupportedAudioExtension(entry))
            continue;

        const auto canonical = entry.getFullPathName();
        if (seenPaths.count(canonical) > 0)
            continue;
        seenPaths.insert(canonical);

        LogicAudioFileInfo info;
        info.file = entry;
        info.displayName = entry.getFileName();
        info.subLocation = label;
        info.lastModifiedMs = entry.getLastModificationTime().toMilliseconds();

        if (auto reader = std::unique_ptr<juce::AudioFormatReader>(formatManager.createReaderFor(entry)))
        {
            info.sampleRate = reader->sampleRate;
            info.numChannels = static_cast<int>(reader->numChannels);
            if (reader->sampleRate > 0.0)
                info.durationSeconds = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
        }

        out.push_back(std::move(info));
    }
}

// ==============================================================================
// Smart Logic Pro Audio Region Detection (in-process NSAccessibility + AX fallback)
// ==============================================================================

struct RawRegionCandidate
{
    NSString* text = nil;
    juce::String source;
    int priorityBonus = 0;
};

id safeAxAttr(id elem, SEL modernSel, NSAccessibilityAttributeName legacyAttr)
{
    if (elem == nil)
        return nil;

    @try
    {
        if (modernSel != nullptr && [elem respondsToSelector:modernSel])
        {
           #pragma clang diagnostic push
           #pragma clang diagnostic ignored "-Warc-performSelector-leaks"
            id val = [elem performSelector:modernSel];
           #pragma clang diagnostic pop
            if (val != nil)
                return val;
        }
        if (legacyAttr != nil && [elem respondsToSelector:@selector(accessibilityAttributeValue:)])
        {
            return [elem accessibilityAttributeValue:legacyAttr];
        }
    }
    @catch (NSException*)
    {
        return nil;
    }
    return nil;
}

NSString* safeAxString(id elem, SEL modernSel, NSAccessibilityAttributeName legacyAttr)
{
    id val = safeAxAttr(elem, modernSel, legacyAttr);
    if ([val isKindOfClass:[NSString class]])
    {
        NSString* s = (NSString*)val;
        if ([s length] > 0)
            return s;
    }
    return nil;
}

NSArray* safeAxArray(id elem, SEL modernSel, NSAccessibilityAttributeName legacyAttr)
{
    id val = safeAxAttr(elem, modernSel, legacyAttr);
    if ([val isKindOfClass:[NSArray class]])
        return (NSArray*)val;
    return nil;
}

bool safeAxIsSelected(id elem)
{
    if (elem == nil)
        return false;
    @try
    {
        if ([elem respondsToSelector:@selector(isAccessibilitySelected)])
        {
            if ([(id<NSAccessibility>)elem isAccessibilitySelected])
                return true;
        }
        if ([elem respondsToSelector:@selector(accessibilityAttributeValue:)])
        {
            id val = [elem accessibilityAttributeValue:NSAccessibilitySelectedAttribute];
            if ([val respondsToSelector:@selector(boolValue)] && [val boolValue])
                return true;
        }
    }
    @catch (NSException*)
    {
    }
    return false;
}

void appendElementTextCandidates(id elem,
                                 const juce::String& source,
                                 int priorityBonus,
                                 std::vector<RawRegionCandidate>& out)
{
    if (elem == nil)
        return;

    NSString* title = safeAxString(elem, @selector(accessibilityTitle), NSAccessibilityTitleAttribute);
    NSString* label = safeAxString(elem, @selector(accessibilityLabel), nil);
    NSString* desc  = safeAxString(elem, @selector(accessibilityDescription), NSAccessibilityDescriptionAttribute);
    NSString* value = safeAxString(elem, @selector(accessibilityValue), NSAccessibilityValueAttribute);

    auto addIfUseful = [&](NSString* s, int extra)
    {
        if (s == nil)
            return;
        NSString* trimmed = [s stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
        if ([trimmed length] < 2 || [trimmed length] > 260)
            return;
        out.push_back({ trimmed, source, priorityBonus + extra });
    };

    addIfUseful(title, 4);
    addIfUseful(label, 3);
    addIfUseful(desc, 2);
    addIfUseful(value, 1);
}

void extractTextFromSubtreeShallow(id elem,
                                   int depth,
                                   const juce::String& source,
                                   int priorityBonus,
                                   std::vector<RawRegionCandidate>& out)
{
    if (elem == nil || depth > 2)
        return;

    appendElementTextCandidates(elem, source, priorityBonus, out);

    NSArray* children = safeAxArray(elem, @selector(accessibilityChildren), NSAccessibilityChildrenAttribute);
    const NSUInteger limit = std::min<NSUInteger>([children count], 12);
    for (NSUInteger i = 0; i < limit; ++i)
        extractTextFromSubtreeShallow(children[i], depth + 1, source, priorityBonus, out);
}

bool isPlaceholderRegionInspectorText(NSString* s)
{
    NSString* lower = [[s stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] lowercaseString];
    if ([lower length] == 0)
        return true;
    if ([lower isEqualToString:@"-"] || [lower isEqualToString:@"--"] || [lower isEqualToString:@"---"])
        return true;
    if ([lower containsString:@"defaults"] || [lower containsString:@"padrões"] || [lower containsString:@"padroes"])
        return true;
    if ([lower containsString:@"selected"] || [lower containsString:@"selecionad"])
        return true;
    if ([lower containsString:@"multiple"] || [lower containsString:@"múltipl"] || [lower containsString:@"multipl"])
        return true;
    if ([lower isEqualToString:@"region"] || [lower isEqualToString:@"região"] || [lower isEqualToString:@"regiao"])
        return true;
    return false;
}

void maybeExtractInspectorRegionText(NSString* text, std::vector<RawRegionCandidate>& out)
{
    if (text == nil || [text length] < 4 || [text length] > 260)
        return;

    NSString* trimmed = [text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    NSString* lower = [trimmed lowercaseString];

    NSArray<NSString*>* prefixes = @[ @"region:", @"região:", @"regiao:", @"audio region:", @"região de áudio:", @"regiao de audio:" ];
    for (NSString* prefix in prefixes)
    {
        if ([lower hasPrefix:prefix])
        {
            NSString* rest = [[trimmed substringFromIndex:[prefix length]]
                                  stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
            if (!isPlaceholderRegionInspectorText(rest))
                out.push_back({ rest, "inspector", 35 });
            return;
        }
    }
}

void walkLogicAccessibilityElement(id elem,
                                   int depth,
                                   int& visitedCount,
                                   std::vector<RawRegionCandidate>& out)
{
    if (elem == nil || depth > 12 || visitedCount > 1200)
        return;
    ++visitedCount;

    NSString* role = safeAxString(elem, @selector(accessibilityRole), NSAccessibilityRoleAttribute);
    NSString* desc = safeAxString(elem, @selector(accessibilityDescription), NSAccessibilityDescriptionAttribute);
    NSString* title = safeAxString(elem, @selector(accessibilityTitle), NSAccessibilityTitleAttribute);
    NSString* value = safeAxString(elem, @selector(accessibilityValue), NSAccessibilityValueAttribute);

    // Check Region Inspector headers ("Region: <RegionName>" / "Região: <RegionName>")
    maybeExtractInspectorRegionText(title, out);
    maybeExtractInspectorRegionText(desc, out);
    maybeExtractInspectorRegionText(value, out);

    // 1. Tracks Contents / Layout Area (regions are AXLayoutItems inside AXLayoutArea)
    if (role != nil && [role isEqualToString:NSAccessibilityLayoutAreaRole])
    {
        NSArray* selChildren = safeAxArray(elem, @selector(accessibilitySelectedChildren), NSAccessibilitySelectedChildrenAttribute);
        const NSUInteger selLimit = std::min<NSUInteger>([selChildren count], 8);
        for (NSUInteger i = 0; i < selLimit; ++i)
            appendElementTextCandidates(selChildren[i], "tracks", 50, out);

        // If selectedChildren wasn't populated directly on the LayoutArea, check direct children safely
        if ([selChildren count] == 0)
        {
            NSArray* children = safeAxArray(elem, @selector(accessibilityChildren), NSAccessibilityChildrenAttribute);
            const NSUInteger limit = std::min<NSUInteger>([children count], 160);
            for (NSUInteger i = 0; i < limit; ++i)
            {
                id child = children[i];
                if (safeAxIsSelected(child))
                {
                    appendElementTextCandidates(child, "tracks", 48, out);
                    continue;
                }
                NSString* childRole = safeAxString(child, @selector(accessibilityRole), NSAccessibilityRoleAttribute);
                if (childRole != nil && ([childRole isEqualToString:NSAccessibilityGroupRole]
                                         || [childRole isEqualToString:NSAccessibilityLayoutAreaRole]))
                {
                    NSArray* subSel = safeAxArray(child, @selector(accessibilitySelectedChildren), NSAccessibilitySelectedChildrenAttribute);
                    const NSUInteger subLimit = std::min<NSUInteger>([subSel count], 6);
                    for (NSUInteger j = 0; j < subLimit; ++j)
                        appendElementTextCandidates(subSel[j], "tracks", 48, out);
                }
            }
        }
        return; // Don't recurse deep into hundreds of unselected layout items
    }

    // 2. Project Audio Browser / File list (AXOutline / AXTable)
    if (role != nil && ([role isEqualToString:NSAccessibilityOutlineRole]
                        || [role isEqualToString:NSAccessibilityTableRole]))
    {
        NSArray* selRows = safeAxArray(elem, @selector(accessibilitySelectedRows), NSAccessibilitySelectedRowsAttribute);
        if ([selRows count] == 0)
            selRows = safeAxArray(elem, @selector(accessibilitySelectedChildren), NSAccessibilitySelectedChildrenAttribute);

        const NSUInteger rowLimit = std::min<NSUInteger>([selRows count], 6);
        for (NSUInteger i = 0; i < rowLimit; ++i)
            extractTextFromSubtreeShallow(selRows[i], 0, "browser", 30, out);

        return; // Don't walk all unselected table rows
    }

    // Also inspect selectedChildren on generic groups that expose them (e.g. Track lanes)
    if (role != nil && [role isEqualToString:NSAccessibilityGroupRole])
    {
        NSArray* selChildren = safeAxArray(elem, @selector(accessibilitySelectedChildren), NSAccessibilitySelectedChildrenAttribute);
        const NSUInteger selLimit = std::min<NSUInteger>([selChildren count], 6);
        for (NSUInteger i = 0; i < selLimit; ++i)
            appendElementTextCandidates(selChildren[i], "tracks_group", 40, out);
    }

    // Skip leaf control roles to stay fast
    if (role != nil && ([role isEqualToString:NSAccessibilitySliderRole]
                        || [role isEqualToString:NSAccessibilityScrollBarRole]
                        || [role isEqualToString:NSAccessibilityMenuBarRole]
                        || [role isEqualToString:NSAccessibilityMenuRole]
                        || [role isEqualToString:NSAccessibilityImageRole]))
    {
        return;
    }

    NSArray* children = safeAxArray(elem, @selector(accessibilityChildren), NSAccessibilityChildrenAttribute);
    const NSUInteger limit = std::min<NSUInteger>([children count], 60);
    for (NSUInteger i = 0; i < limit && visitedCount <= 1200; ++i)
        walkLogicAccessibilityElement(children[i], depth + 1, visitedCount, out);
}

void collectInProcessLogicCandidates(NSWindow* ignoreWindow, std::vector<RawRegionCandidate>& out)
{
    if (!isHostedInLogicPro())
        return;

    // 1. Check currently focused UI element (if not in our plugin window)
    @try
    {
        id focused = [NSApp accessibilityFocusedUIElement];
        if (focused != nil)
        {
            id focusedWin = safeAxAttr(focused, @selector(accessibilityWindow), NSAccessibilityWindowAttribute);
            if (focusedWin == nil || focusedWin != ignoreWindow)
            {
                appendElementTextCandidates(focused, "focus", 20, out);
                maybeExtractInspectorRegionText(safeAxString(focused, @selector(accessibilityTitle), NSAccessibilityTitleAttribute), out);
                maybeExtractInspectorRegionText(safeAxString(focused, @selector(accessibilityValue), NSAccessibilityValueAttribute), out);
            }
        }
    }
    @catch (NSException*)
    {
    }

    // 2. Inspect visible Logic Pro project windows (Tracks, Project Audio, Audio File Editor)
    NSArray<NSWindow*>* windows = [NSApp orderedWindows];
    int scannedWindows = 0;
    for (NSWindow* win in windows)
    {
        if (scannedWindows >= 3)
            break;
        if (![win isVisible] || win == ignoreWindow)
            continue;

        NSString* winTitle = [win title];
        if (winTitle == nil || [winTitle length] == 0)
            continue;

        // Skip plugin windows (e.g. Stem Splitter or tiny floating inspectors/palettes)
        if ([winTitle rangeOfString:@"Stem Splitter" options:NSCaseInsensitiveSearch].location != NSNotFound)
            continue;

        const NSRect frame = [win frame];
        if (frame.size.width < 320.0 || frame.size.height < 220.0)
            continue;

        int visited = 0;
        walkLogicAccessibilityElement(win, 0, visited, out);
        ++scannedWindows;
    }
}

// Optional out-of-process AXUIElement fallback (ONLY when Accessibility permission is already granted; never prompts)
NSString* copyAXStringAttr(AXUIElementRef elem, CFStringRef attr)
{
    CFTypeRef ref = nullptr;
    if (AXUIElementCopyAttributeValue(elem, attr, &ref) == kAXErrorSuccess && ref != nullptr)
    {
        NSString* result = nil;
        if (CFGetTypeID(ref) == CFStringGetTypeID())
            result = [NSString stringWithString:(__bridge NSString*)ref];
        CFRelease(ref);
        return result;
    }
    return nil;
}

void walkExternalAXElement(AXUIElementRef elem,
                           int depth,
                           int& visited,
                           std::vector<RawRegionCandidate>& out)
{
    if (elem == nullptr || depth > 10 || visited > 600)
        return;
    ++visited;

    NSString* role = copyAXStringAttr(elem, kAXRoleAttribute);
    NSString* title = copyAXStringAttr(elem, kAXTitleAttribute);
    NSString* desc = copyAXStringAttr(elem, kAXDescriptionAttribute);
    NSString* value = copyAXStringAttr(elem, kAXValueAttribute);

    maybeExtractInspectorRegionText(title, out);
    maybeExtractInspectorRegionText(desc, out);
    maybeExtractInspectorRegionText(value, out);

    if (role != nil && [role isEqualToString:(NSString*)kAXLayoutAreaRole])
    {
        CFTypeRef selRef = nullptr;
        if (AXUIElementCopyAttributeValue(elem, kAXSelectedChildrenAttribute, &selRef) == kAXErrorSuccess && selRef != nullptr)
        {
            if (CFGetTypeID(selRef) == CFArrayGetTypeID())
            {
                NSArray* selArr = (__bridge NSArray*)selRef;
                const NSUInteger limit = std::min<NSUInteger>([selArr count], 6);
                for (NSUInteger i = 0; i < limit; ++i)
                {
                    AXUIElementRef child = (__bridge AXUIElementRef)selArr[i];
                    NSString* ct = copyAXStringAttr(child, kAXTitleAttribute);
                    NSString* cd = copyAXStringAttr(child, kAXDescriptionAttribute);
                    if (ct != nil && [ct length] >= 2)
                        out.push_back({ ct, "ax_tracks", 50 });
                    if (cd != nil && [cd length] >= 2)
                        out.push_back({ cd, "ax_tracks", 48 });
                }
            }
            CFRelease(selRef);
        }
        return;
    }

    if (role != nil && ([role isEqualToString:(NSString*)kAXOutlineRole]
                        || [role isEqualToString:(NSString*)kAXTableRole]))
    {
        CFTypeRef selRef = nullptr;
        if (AXUIElementCopyAttributeValue(elem, kAXSelectedRowsAttribute, &selRef) == kAXErrorSuccess && selRef != nullptr)
        {
            if (CFGetTypeID(selRef) == CFArrayGetTypeID())
            {
                NSArray* rows = (__bridge NSArray*)selRef;
                const NSUInteger limit = std::min<NSUInteger>([rows count], 4);
                for (NSUInteger i = 0; i < limit; ++i)
                {
                    AXUIElementRef row = (__bridge AXUIElementRef)rows[i];
                    NSString* rt = copyAXStringAttr(row, kAXTitleAttribute);
                    NSString* rd = copyAXStringAttr(row, kAXDescriptionAttribute);
                    if (rt != nil && [rt length] >= 2)
                        out.push_back({ rt, "ax_browser", 30 });
                    if (rd != nil && [rd length] >= 2)
                        out.push_back({ rd, "ax_browser", 28 });
                }
            }
            CFRelease(selRef);
        }
        return;
    }

    CFTypeRef childrenRef = nullptr;
    if (AXUIElementCopyAttributeValue(elem, kAXChildrenAttribute, &childrenRef) == kAXErrorSuccess && childrenRef != nullptr)
    {
        if (CFGetTypeID(childrenRef) == CFArrayGetTypeID())
        {
            NSArray* children = (__bridge NSArray*)childrenRef;
            const NSUInteger limit = std::min<NSUInteger>([children count], 40);
            for (NSUInteger i = 0; i < limit && visited <= 600; ++i)
            {
                AXUIElementRef child = (__bridge AXUIElementRef)children[i];
                walkExternalAXElement(child, depth + 1, visited, out);
            }
        }
        CFRelease(childrenRef);
    }
}

void collectOutOfProcessLogicCandidates(std::vector<RawRegionCandidate>& out)
{
    if (isHostedInLogicPro())
        return;
    if (!AXIsProcessTrusted())
        return;

    NSArray<NSRunningApplication*>* apps = [NSRunningApplication runningApplicationsWithBundleIdentifier:@"com.apple.logic10"];
    if ([apps count] == 0)
        return;

    pid_t pid = apps[0].processIdentifier;
    if (pid <= 0)
        return;

    AXUIElementRef appElem = AXUIElementCreateApplication(pid);
    if (appElem == nullptr)
        return;

    CFTypeRef mainWinRef = nullptr;
    if (AXUIElementCopyAttributeValue(appElem, kAXMainWindowAttribute, &mainWinRef) == kAXErrorSuccess && mainWinRef != nullptr)
    {
        int visited = 0;
        walkExternalAXElement((AXUIElementRef)mainWinRef, 0, visited, out);
        CFRelease(mainWinRef);
    }
    CFRelease(appElem);
}

// ==============================================================================
// Unicode-safe (NFC) normalization & Logic Pro region-name to audio-file matcher
// ==============================================================================

NSString* normalizeNfcLower(NSString* s)
{
    if (s == nil)
        return @"";
    NSString* nfc = [[s precomposedStringWithCanonicalMapping]
                        stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    return [nfc lowercaseString];
}

NSString* foldDiacritics(NSString* s)
{
    if (s == nil)
        return @"";
    return [s stringByFoldingWithOptions:(NSCaseInsensitiveSearch | NSDiacriticInsensitiveSearch)
                                  locale:[NSLocale currentLocale]];
}

NSString* stripSurroundingQuotes(NSString* s)
{
    NSCharacterSet* quoteSet = [NSCharacterSet characterSetWithCharactersInString:@"\"'“”‘’«»"];
    return [s stringByTrimmingCharactersInSet:quoteSet];
}

NSString* stripKnownRegionPrefixes(NSString* s)
{
    NSString* cur = [s stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    NSString* lower = [cur lowercaseString];
    NSArray<NSString*>* prefixes = @[
        @"audio region:", @"audio region ",
        @"região de áudio:", @"região de áudio ",
        @"regiao de audio:", @"regiao de audio ",
        @"region:", @"region ",
        @"região:", @"região ",
        @"regiao:", @"regiao "
    ];
    for (NSString* p in prefixes)
    {
        if ([lower hasPrefix:p])
        {
            cur = [[cur substringFromIndex:[p length]]
                       stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
            break;
        }
    }
    return stripSurroundingQuotes(cur);
}

NSString* stripRegexSuffix(NSString* s, NSString* pattern)
{
    NSError* err = nil;
    NSRegularExpression* re = [NSRegularExpression regularExpressionWithPattern:pattern options:0 error:&err];
    if (re == nil || err != nil)
        return s;
    NSString* out = [re stringByReplacingMatchesInString:s options:0 range:NSMakeRange(0, [s length]) withTemplate:@""];
    return [out stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
}

bool isBoundaryChar(unichar c)
{
    return c == ' ' || c == '.' || c == '_' || c == '-' || c == '#' || c == '(' || c == ')'
        || c == '[' || c == ']' || c == ',' || c == ':' || c == '/';
}

int scoreCandidateAgainstFile(NSString* candidateRaw,
                              NSString* fileNameNorm,
                              NSString* fileStemNorm,
                              NSString* fileStemFolded)
{
    NSString* cleaned = normalizeNfcLower(stripKnownRegionPrefixes(candidateRaw));
    if ([cleaned length] < 2)
        return 0;

    // VoiceOver often appends ", Track 2, 1 1 1 1" or " (Audio Region)" — keep both full and first segment
    NSString* firstSegment = cleaned;
    NSRange commaRange = [cleaned rangeOfString:@","];
    if (commaRange.location != NSNotFound && commaRange.location >= 2)
    {
        firstSegment = [[cleaned substringToIndex:commaRange.location]
                            stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
        firstSegment = stripSurroundingQuotes(firstSegment);
    }

    // Strip known Logic slice suffixes (.1, .12, (2), _bip) while keeping #01 intact first
    NSString* noSlice = stripRegexSuffix(firstSegment, @"(?:\\.\\d+|\\s*\\(\\d+\\)|\\s*-\\s*comp\\s+[a-z0-9]+)+$");
    NSString* noHash  = stripRegexSuffix(noSlice, @"(?:#\\d+|_\\d+)$");

    // Also strip trailing audio extension from candidate if present
    NSString* noExt = stripRegexSuffix(firstSegment, @"\\.(?:wav|aiff?|caf|mp3|flac|m4a)$");

    // Tier 1: Exact full filename (e.g. "voz principal.wav")
    if ([firstSegment isEqualToString:fileNameNorm] || [cleaned isEqualToString:fileNameNorm])
        return 1000;

    // Tier 2: Exact stem match (e.g. "voz principal")
    if ([firstSegment isEqualToString:fileStemNorm] || [noExt isEqualToString:fileStemNorm])
        return 950;

    // Tier 3: Exact match after stripping Logic cut/slice suffix (".1", ".2", "(2)")
    if ([noSlice length] >= 2 && [noSlice isEqualToString:fileStemNorm])
        return 910;

    // Tier 4: Exact match after stripping "#01" / "_1"
    if ([noHash length] >= 2 && [noHash isEqualToString:fileStemNorm])
        return 860;

    // Tier 5: Diacritic-folded exact match
    NSString* segFolded = foldDiacritics(noSlice);
    if ([segFolded length] >= 2 && [segFolded isEqualToString:fileStemFolded])
        return 820;

    NSString* hashFolded = foldDiacritics(noHash);
    if ([hashFolded length] >= 2 && [hashFolded isEqualToString:fileStemFolded])
        return 790;

    // Tier 6: Candidate starts with file stem followed by a clear boundary (prefer longest stem)
    const NSUInteger stemLen = [fileStemNorm length];
    if (stemLen >= 3)
    {
        if ([firstSegment hasPrefix:fileStemNorm] && [firstSegment length] > stemLen)
        {
            const unichar nextCh = [firstSegment characterAtIndex:stemLen];
            if (isBoundaryChar(nextCh))
                return 700 + static_cast<int>(std::min<NSUInteger>(stemLen, 80));
        }
        if ([segFolded hasPrefix:fileStemFolded] && [segFolded length] > [fileStemFolded length])
        {
            const unichar nextCh = [segFolded characterAtIndex:[fileStemFolded length]];
            if (isBoundaryChar(nextCh))
                return 680 + static_cast<int>(std::min<NSUInteger>([fileStemFolded length], 80));
        }
    }

    // Tier 7: File stem (len >= 4) appears as a bounded token inside candidate
    if (stemLen >= 4)
    {
        NSRange r = [cleaned rangeOfString:fileStemNorm];
        if (r.location != NSNotFound)
        {
            const bool leftOk  = (r.location == 0) || isBoundaryChar([cleaned characterAtIndex:r.location - 1]);
            const NSUInteger endPos = r.location + r.length;
            const bool rightOk = (endPos >= [cleaned length]) || isBoundaryChar([cleaned characterAtIndex:endPos]);
            if (leftOk && rightOk)
                return 600 + static_cast<int>(std::min<NSUInteger>(stemLen, 80));
        }
    }

    return 0;
}

struct LogicClickMonitorHandle
{
    id monitor = nil;
    std::function<void()> callback;
};

} // namespace

std::vector<LogicProjectInfo> LogicProjectScanner::findRecentProjects(int maxCount)
{
    std::vector<LogicProjectInfo> projects;
    std::set<juce::String> seen;

    auto addCandidate = [&](const juce::File& f)
    {
        if (!f.exists())
            return;
        const auto full = f.getFullPathName();
        if (full.contains("/.Trash/") || full.contains("/Project File Backups/"))
            return;
        if (seen.insert(full).second)
            projects.push_back(makeProjectInfo(f));
    };

    // 1. Check Logic's DefaultDir3 for .logicx bundles
    const auto defaultDir = readLogicDefaultDir3();
    if (defaultDir.isDirectory())
    {
        juce::Array<juce::File> found;
        defaultDir.findChildFiles(found, juce::File::findDirectories, false, "*.logicx");
        for (const auto& f : found)
            addCandidate(f);
    }

    // 2. Spotlight query for .logicx projects across user home (fast, non-blocking via mdfind)
    juce::ChildProcess mdfind;
    const juce::StringArray cmd { "/usr/bin/mdfind", "-onlyin",
                                  juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFullPathName(),
                                  "kMDItemFSName == '*.logicx'" };
    if (mdfind.start(cmd))
    {
        const auto output = mdfind.readAllProcessOutput();
        mdfind.waitForProcessToFinish(1500);

        juce::StringArray lines;
        lines.addLines(output);
        for (const auto& line : lines)
        {
            const auto trimmed = line.trim();
            if (trimmed.isNotEmpty())
                addCandidate(juce::File(trimmed));
        }
    }

    // 3. Sort most recently modified first
    std::sort(projects.begin(), projects.end(), [](const LogicProjectInfo& a, const LogicProjectInfo& b)
    {
        return a.lastModifiedMs > b.lastModifiedMs;
    });

    if (static_cast<int>(projects.size()) > maxCount)
        projects.resize(static_cast<size_t>(maxCount));

    return projects;
}

LogicProjectInfo LogicProjectScanner::detectActiveProject()
{
    const auto activeHint = extractActiveLogicWindowProjectTitle();

    // If representedURL gave us the exact .logicx path, return it immediately!
    if (activeHint.startsWithChar('/'))
    {
        juce::File direct(activeHint);
        if (direct.exists())
            return makeProjectInfo(direct);
    }

    auto recents = findRecentProjects(25);

    // Match the frontmost Logic Pro window title against known .logicx projects
    if (activeHint.isNotEmpty())
    {
        for (const auto& proj : recents)
        {
            if (proj.name.equalsIgnoreCase(activeHint))
                return proj;
        }
        for (const auto& proj : recents)
        {
            if (proj.name.containsIgnoreCase(activeHint) || activeHint.containsIgnoreCase(proj.name))
                return proj;
        }
    }

    // Check DefaultDir3 directly if it contains a .logicx or Audio Files
    const auto defaultDir = readLogicDefaultDir3();
    if (defaultDir.isDirectory())
    {
        juce::Array<juce::File> bundles;
        defaultDir.findChildFiles(bundles, juce::File::findDirectories, false, "*.logicx");
        if (!bundles.isEmpty())
            return makeProjectInfo(bundles.getFirst());

        if (defaultDir.getChildFile("Audio Files").isDirectory())
            return makeProjectInfo(defaultDir);
    }

    if (!recents.empty())
        return recents.front();

    // Final fallback: ~/Music/Logic
    const auto musicLogic = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Logic");
    if (musicLogic.isDirectory())
        return makeProjectInfo(musicLogic);

    return {};
}

std::vector<LogicAudioFileInfo> LogicProjectScanner::scanAudioFiles(const juce::File& projectRoot)
{
    std::vector<LogicAudioFileInfo> results;
    if (!projectRoot.exists())
        return results;

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();
   #if JUCE_MAC
    formatManager.registerFormat(new juce::CoreAudioFormat(), false);
   #endif

    std::set<juce::String> seenPaths;

    const bool isPackage = projectRoot.getFileExtension().equalsIgnoreCase(".logicx");
    if (isPackage)
    {
        // Standard Logic Pro Package layout: Project.logicx/Media/Audio Files & Bounces
        collectAudioFromDirectory(projectRoot.getChildFile("Media").getChildFile("Audio Files"),
                                  "Audio Files", 1, seenPaths, results, formatManager);
        collectAudioFromDirectory(projectRoot.getChildFile("Bounces"),
                                  "Bounces", 1, seenPaths, results, formatManager);

        // Also scan sibling Audio Files / Bounces / Mix folders inside the enclosing project directory
        const auto parentDir = projectRoot.getParentDirectory();
        if (parentDir.isDirectory()
            && parentDir != juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
            && parentDir != juce::File::getSpecialLocation(juce::File::userHomeDirectory)
            && parentDir != juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Logic"))
        {
            collectAudioFromDirectory(parentDir.getChildFile("Audio Files"),
                                      "Audio Files", 1, seenPaths, results, formatManager);
            collectAudioFromDirectory(parentDir.getChildFile("Bounces"),
                                      "Bounces", 1, seenPaths, results, formatManager);
            collectAudioFromDirectory(parentDir,
                                      parentDir.getFileName(), 1, seenPaths, results, formatManager);
        }
    }
    else if (projectRoot.isDirectory())
    {
        // Standard Logic Pro Folder project layout
        collectAudioFromDirectory(projectRoot.getChildFile("Audio Files"),
                                  "Audio Files", 1, seenPaths, results, formatManager);
        collectAudioFromDirectory(projectRoot.getChildFile("Bounces"),
                                  "Bounces", 1, seenPaths, results, formatManager);

        // Also inspect any .logicx package directly inside this folder
        juce::Array<juce::File> packages;
        projectRoot.findChildFiles(packages, juce::File::findDirectories, false, "*.logicx");
        for (const auto& pkg : packages)
        {
            collectAudioFromDirectory(pkg.getChildFile("Media").getChildFile("Audio Files"),
                                      "Audio Files", 1, seenPaths, results, formatManager);
            collectAudioFromDirectory(pkg.getChildFile("Bounces"),
                                      "Bounces", 1, seenPaths, results, formatManager);
        }

        // And loose audio files / mix subfolders directly in the project folder
        collectAudioFromDirectory(projectRoot, projectRoot.getFileName(), 1, seenPaths, results, formatManager);
    }

    // Sort: Audio Files first, then Bounces/other; within each group newest modified first
    std::sort(results.begin(), results.end(), [](const LogicAudioFileInfo& a, const LogicAudioFileInfo& b)
    {
        const bool aMain = (a.subLocation == "Audio Files");
        const bool bMain = (b.subLocation == "Audio Files");
        if (aMain != bMain)
            return aMain;
        if (a.lastModifiedMs != b.lastModifiedMs)
            return a.lastModifiedMs > b.lastModifiedMs;
        return a.displayName.compareNatural(b.displayName) < 0;
    });

    return results;
}

LogicSelectionInfo LogicProjectScanner::detectSelectedAudioRegion(const std::vector<LogicAudioFileInfo>& projectFiles,
                                                                  void* ignoreNativeView)
{
    LogicSelectionInfo result;

    @autoreleasepool
    {
        NSWindow* ignoreWindow = nil;
        if (ignoreNativeView != nullptr)
        {
            id obj = (__bridge id)ignoreNativeView;
            if ([obj isKindOfClass:[NSView class]])
                ignoreWindow = [(NSView*)obj window];
            else if ([obj isKindOfClass:[NSWindow class]])
                ignoreWindow = (NSWindow*)obj;
        }

        std::vector<RawRegionCandidate> candidates;
        if (isHostedInLogicPro())
            collectInProcessLogicCandidates(ignoreWindow, candidates);
        else
            collectOutOfProcessLogicCandidates(candidates);

        if (candidates.empty())
            return result;

        // Pre-normalize project audio filenames once
        struct NormalizedAudioEntry
        {
            size_t index = 0;
            NSString* nameNorm = nil;
            NSString* stemNorm = nil;
            NSString* stemFolded = nil;
        };

        std::vector<NormalizedAudioEntry> normFiles;
        normFiles.reserve(projectFiles.size());
        for (size_t i = 0; i < projectFiles.size(); ++i)
        {
            NSString* nameNS = [NSString stringWithUTF8String:projectFiles[i].displayName.toRawUTF8()];
            NSString* stemNS = [NSString stringWithUTF8String:projectFiles[i].file.getFileNameWithoutExtension().toRawUTF8()];
            NSString* nameNorm = normalizeNfcLower(nameNS);
            NSString* stemNorm = normalizeNfcLower(stemNS);
            normFiles.push_back({ i, nameNorm, stemNorm, foldDiacritics(stemNorm) });
        }

        int bestTotalScore = 0;
        size_t bestFileIdx = 0;
        NSString* bestRawText = nil;
        juce::String bestSource;

        // Track highest-priority raw region name even if unmatched (allows triggering a project rescan)
        NSString* topPriorityRaw = nil;
        int topPriorityVal = -1;
        juce::String topPrioritySource;

        for (const auto& cand : candidates)
        {
            if (cand.text == nil)
                continue;

            if (cand.priorityBonus > topPriorityVal)
            {
                topPriorityVal = cand.priorityBonus;
                topPriorityRaw = cand.text;
                topPrioritySource = cand.source;
            }

            for (const auto& nf : normFiles)
            {
                const int matchScore = scoreCandidateAgainstFile(cand.text, nf.nameNorm, nf.stemNorm, nf.stemFolded);
                if (matchScore >= 600)
                {
                    const int total = matchScore + cand.priorityBonus;
                    if (total > bestTotalScore)
                    {
                        bestTotalScore = total;
                        bestFileIdx = nf.index;
                        bestRawText = cand.text;
                        bestSource = cand.source;
                    }
                }
            }
        }

        if (bestTotalScore > 0 && bestRawText != nil)
        {
            NSString* cleanRegion = stripKnownRegionPrefixes(bestRawText);
            result.rawRegionName = juce::String::fromUTF8([cleanRegion UTF8String]);
            result.matchedAudioPath = projectFiles[bestFileIdx].file.getFullPathName();
            result.source = bestSource;
        }
        else if (topPriorityRaw != nil)
        {
            NSString* cleanRegion = stripKnownRegionPrefixes(topPriorityRaw);
            result.rawRegionName = juce::String::fromUTF8([cleanRegion UTF8String]);
            result.source = topPrioritySource;
        }
    }

    return result;
}

void* LogicProjectScanner::installLogicClickMonitor(void* ignoreNativeView, std::function<void()> onExternalClick)
{
    if (!isHostedInLogicPro() || !onExternalClick)
        return nullptr;

    @autoreleasepool
    {
        NSWindow* pluginWinPtr = nil;
        if (ignoreNativeView != nullptr)
        {
            id obj = (__bridge id)ignoreNativeView;
            if ([obj isKindOfClass:[NSView class]])
                pluginWinPtr = [(NSView*)obj window];
            else if ([obj isKindOfClass:[NSWindow class]])
                pluginWinPtr = (NSWindow*)obj;
        }

        auto* handle = new LogicClickMonitorHandle();
        handle->callback = std::move(onExternalClick);

        id monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseUp
                                                           handler:^NSEvent* (NSEvent* event)
        {
            NSWindow* eventWin = [event window];
            if (eventWin != nil && eventWin != pluginWinPtr)
            {
                NSString* title = [eventWin title];
                // Ignore untitled transient popups (e.g. JUCE PopupMenu / CallOutBox)
                if (title != nil && [title length] > 0
                    && [title rangeOfString:@"Stem Splitter" options:NSCaseInsensitiveSearch].location == NSNotFound)
                {
                    if (handle->callback)
                        handle->callback();
                }
            }
            return event;
        }];

       #if !__has_feature(objc_arc)
        handle->monitor = [monitor retain];
       #else
        handle->monitor = monitor;
       #endif

        return static_cast<void*>(handle);
    }
}

void LogicProjectScanner::removeLogicClickMonitor(void* opaqueHandle)
{
    if (opaqueHandle == nullptr)
        return;

    @autoreleasepool
    {
        auto* handle = static_cast<LogicClickMonitorHandle*>(opaqueHandle);
        if (handle->monitor != nil)
        {
            [NSEvent removeMonitor:handle->monitor];
           #if !__has_feature(objc_arc)
            [handle->monitor release];
           #endif
            handle->monitor = nil;
        }
        delete handle;
    }
}

juce::File LogicProjectScanner::resolveCacheDirectory(const juce::File& projectRoot)
{
    if (projectRoot.exists())
    {
        const bool isPackage = projectRoot.getFileExtension().equalsIgnoreCase(".logicx");
        juce::File baseDir = isPackage ? projectRoot.getParentDirectory() : projectRoot;

        // Avoid cluttering Desktop or ~/Music/Logic root if a bare .logicx sits directly there
        const auto desktop = juce::File::getSpecialLocation(juce::File::userDesktopDirectory);
        const auto musicLogic = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Logic");
        if (baseDir.isDirectory() && baseDir != desktop && baseDir != musicLogic)
        {
            auto cacheDir = baseDir.getChildFile("StemSplitter_Cache");
            if (cacheDir.createDirectory().wasOk())
                return cacheDir;
        }
    }

    auto fallback = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                        .getChildFile("Library/Caches/DanielZivkoAudio/StemSplitter");
    fallback.createDirectory();
    return fallback;
}

juce::String LogicProjectScanner::formatDuration(double seconds)
{
    if (seconds <= 0.0)
        return "--:--";
    const int totalSec = static_cast<int>(std::round(seconds));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    return juce::String::formatted("%02d:%02d", mins, secs);
}

} // namespace stemsplitter
