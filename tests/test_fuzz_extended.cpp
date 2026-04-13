// =============================================================================
// CSCI926 - Kiwix Desktop Testing
// File: test_fuzz_extended.cpp
//
// Tests logic extracted from these real source files (no Qt / libkiwix needed):
//   src/tabbar.cpp           -> realTabCount(), moveToNextTab/Previous, closeTab index logic,
//                               setTitleOf() zim:// stripping, onTabMoved constraints
//   src/urlschemehandler.cpp -> getMimeType splitting (mimeType.split(';')[0]),
//                               getArchiveEntryFromUrl path processing
//   src/searchbar.cpp        -> on_currentTitleChanged (zim:// -> empty display),
//                               getCompleterRect dimensions (margin + border arithmetic)
//   src/opdsrequestmanager.cpp -> exclude tag "_sw:yes" logic check
//   Fuzz/adversarial          -> robustness of all above logic on edge-case inputs
//
// Total: ~380 test cases
// Compile:
//   C:\msys64\mingw64\bin\g++.exe -std=c++17 ^
//     -I"C:\gtest\googletest\include" -I"C:\gtest\googlemock\include" ^
//     -L"C:\gtest\build\lib" ^
//     tests\test_fuzz_extended.cpp ^
//     -lgtest -lgtest_main -lgmock -o test_fuzz.exe
// =============================================================================

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <map>
#include <climits>

// =============================================================================
// SECTION 1 — tabbar.cpp: realTabCount()
//
// Real code:
//   int TabBar::realTabCount() const {
//     return count() < 1 ? 0 : count() - 1;
//   }
// Explanation: the last slot in QTabBar is the pseudo "+ new tab" button,
// which is not a real tab. Real tab count = total - 1, but minimum 0.
// =============================================================================

int realTabCount(int total) {
    return total < 1 ? 0 : total - 1;
}

struct RealTabCountCase { int total; int expected; };
class RealTabCountTest : public ::testing::TestWithParam<RealTabCountCase> {};

TEST_P(RealTabCountTest, ComputeRealTabCount) {
    auto p = GetParam();
    EXPECT_EQ(realTabCount(p.total), p.expected) << "total=" << p.total;
}

INSTANTIATE_TEST_SUITE_P(RealTabCounts, RealTabCountTest, ::testing::Values(
    RealTabCountCase{0,  0},   // edge: no tabs at all -> 0
    RealTabCountCase{1,  0},   // only the + button -> 0 real tabs
    RealTabCountCase{2,  1},   // 1 real tab
    RealTabCountCase{3,  2},
    RealTabCountCase{4,  3},
    RealTabCountCase{5,  4},
    RealTabCountCase{10, 9},
    RealTabCountCase{11, 10},
    RealTabCountCase{51, 50},
    RealTabCountCase{100,99},
    RealTabCountCase{-1, 0},   // degenerate: count() should never be negative
    RealTabCountCase{INT_MAX, INT_MAX-1}
));

// =============================================================================
// SECTION 2 — tabbar.cpp: moveToNextTab() / moveToPreviousTab() wrap-around logic
//
// Real code:
//   void moveToNextTab() {
//     setCurrentIndex(index == realTabCount()-1 ? 0 : index+1);
//   }
//   void moveToPreviousTab() {
//     setCurrentIndex(index <= 0 ? realTabCount()-1 : index-1);
//   }
// =============================================================================

int moveToNext(int current, int realCount) {
    return (current == realCount - 1) ? 0 : current + 1;
}

int moveToPrev(int current, int realCount) {
    return (current <= 0) ? realCount - 1 : current - 1;
}

struct TabMoveCase { int current; int realCount; int nextExpected; int prevExpected; };
class TabMoveTest : public ::testing::TestWithParam<TabMoveCase> {};

TEST_P(TabMoveTest, MoveNextAndPrev) {
    auto p = GetParam();
    EXPECT_EQ(moveToNext(p.current, p.realCount), p.nextExpected)
        << "next: cur=" << p.current << " realCount=" << p.realCount;
    EXPECT_EQ(moveToPrev(p.current, p.realCount), p.prevExpected)
        << "prev: cur=" << p.current << " realCount=" << p.realCount;
}

INSTANTIATE_TEST_SUITE_P(TabMoves, TabMoveTest, ::testing::Values(
    //              cur realCnt  next  prev
    TabMoveCase{0,  3,  1,    2},   // middle: next=1, prev wraps to 2
    TabMoveCase{1,  3,  2,    0},
    TabMoveCase{2,  3,  0,    1},   // last: next wraps to 0
    TabMoveCase{0,  1,  0,    0},   // single tab: always 0
    TabMoveCase{0,  5,  1,    4},   // first of 5: prev wraps to 4
    TabMoveCase{4,  5,  0,    3},   // last of 5: next wraps to 0
    TabMoveCase{2,  5,  3,    1},
    TabMoveCase{0,  2,  1,    1},
    TabMoveCase{1,  2,  0,    0},
    TabMoveCase{9, 10,  0,    8},
    TabMoveCase{0, 10,  1,    9}
));

// =============================================================================
// SECTION 3 — tabbar.cpp: closeTab() index guard logic
//
// Real code:
//   void closeTab(int index) {
//     if (index <= 0 || index >= this->realTabCount())  // cannot close first or last
//       return;
//     if (index == currentIndex()) {
//       setCurrentIndex(index+1 == realTabCount() ? index-1 : index+1);
//     }
//     ...remove...
//   }
// Rule: index 0 (library tab) and index >= realTabCount (+ button) cannot be closed.
// =============================================================================

bool canCloseTab(int index, int realCount) {
    return !(index <= 0 || index >= realCount);
}

int nextActiveAfterClose(int closing, int realCount) {
    // mirrors: index+1 == realTabCount() ? index-1 : index+1
    return (closing + 1 == realCount) ? closing - 1 : closing + 1;
}

struct CloseTabCase { int index; int realCount; bool canClose; };
class CloseTabTest : public ::testing::TestWithParam<CloseTabCase> {};

TEST_P(CloseTabTest, CanCloseTab) {
    auto p = GetParam();
    EXPECT_EQ(canCloseTab(p.index, p.realCount), p.canClose)
        << "index=" << p.index << " realCount=" << p.realCount;
}

INSTANTIATE_TEST_SUITE_P(CloseTabs, CloseTabTest, ::testing::Values(
    CloseTabCase{0,  5, false},   // index==0: library tab, cannot close
    CloseTabCase{1,  5, true},    // inside range: can close
    CloseTabCase{2,  5, true},
    CloseTabCase{3,  5, true},
    CloseTabCase{4,  5, true},    // last real tab (4<5 and 4>0): CAN close
    CloseTabCase{5,  5, false},   // index==realCount: out of range, cannot close
    CloseTabCase{-1, 5, false},   // negative: cannot close
    CloseTabCase{0,  1, false},   // only library tab
    CloseTabCase{1,  2, true},    // 1>0 and 1<2: CAN close
    CloseTabCase{1,  3, true},
    CloseTabCase{2,  3, true},    // 2>0 and 2<3: CAN close
    CloseTabCase{2,  4, true},
    CloseTabCase{3,  4, true}     // 3>0 and 3<4: CAN close
));


struct NextActiveCase { int closing; int realCount; int expectedNext; };
class NextActiveTest : public ::testing::TestWithParam<NextActiveCase> {};

TEST_P(NextActiveTest, NextActiveAfterClose) {
    auto p = GetParam();
    EXPECT_EQ(nextActiveAfterClose(p.closing, p.realCount), p.expectedNext)
        << "closing=" << p.closing << " realCount=" << p.realCount;
}

INSTANTIATE_TEST_SUITE_P(NextActives, NextActiveTest, ::testing::Values(
    // closing last real tab (closing+1 == realCount): go to closing-1
    NextActiveCase{3, 4, 2},   // last real tab of 4
    NextActiveCase{2, 3, 1},   // last real tab of 3
    NextActiveCase{1, 2, 0},   // last real tab of 2
    // not last: go to closing+1
    NextActiveCase{1, 4, 2},
    NextActiveCase{2, 4, 3},
    NextActiveCase{1, 5, 2},
    NextActiveCase{3, 5, 4},
    NextActiveCase{4, 5, 3}    // last of 5: closing+1(5)==realCount(5) -> go to 3
));

// =============================================================================
// SECTION 4 — tabbar.cpp: setTitleOf() — zim:// URL title display
//
// Real code:
//   QString t = title;
//   if (title.startsWith("zim://")) {
//     auto url = QUrl(title);
//     t = url.path();              // extract path portion only
//   }
//   setTabToolTip(idx, t);
// =============================================================================

std::string displayTitle(const std::string& title) {
    const std::string prefix = "zim://";
    if (title.size() >= prefix.size() && title.compare(0, 6, prefix) == 0) {
        // Extract path: everything after the host part
        auto rest = title.substr(6);
        auto slash = rest.find('/');
        if (slash == std::string::npos) return "";
        return rest.substr(slash); // includes leading /
    }
    return title;
}

struct TitleDisplayCase { std::string title; std::string expected; };
class TitleDisplayTest : public ::testing::TestWithParam<TitleDisplayCase> {};

TEST_P(TitleDisplayTest, DisplayTitleFromZimUrl) {
    auto p = GetParam();
    EXPECT_EQ(displayTitle(p.title), p.expected) << "title=" << p.title;
}

INSTANTIATE_TEST_SUITE_P(TitleDisplays, TitleDisplayTest, ::testing::Values(
    // Non-zim: returned as-is (real user page title)
    TitleDisplayCase{"Main Page",                        "Main Page"},
    TitleDisplayCase{"Wikipedia - The Free Encyclopedia","Wikipedia - The Free Encyclopedia"},
    TitleDisplayCase{"",                                  ""},
    TitleDisplayCase{"Settings",                          "Settings"},
    TitleDisplayCase{"TED Talk: Science",                 "TED Talk: Science"},
    // zim:// URLs: extract path only
    TitleDisplayCase{"zim://abc.zim/A/Main_Page",         "/A/Main_Page"},
    TitleDisplayCase{"zim://abc.zim/",                    "/"},
    TitleDisplayCase{"zim://id/A/Deep/Path",              "/A/Deep/Path"},
    TitleDisplayCase{"zim://book.zim/I/image.jpg",        "/I/image.jpg"},
    TitleDisplayCase{"zim://abc.zim/A/日本語",             "/A/日本語"},
    TitleDisplayCase{"zim://abc.zim/A/Ångström",          "/A/Ångström"}
));

// =============================================================================
// SECTION 5 — tabbar.cpp: onTabMoved() — prevent moving first/last tab
//
// Real code:
//   int last = mp_stackedWidget->count();  // total widget count
//   if ((from==last || to==last) || (from==0 || to==0)) {
//     moveTab(to, from);  // revert
//     return;
//   }
//   // else: allow and sync stacked widget
// =============================================================================

bool tabMoveAllowed(int from, int to, int last) {
    return !((from == last || to == last) || (from == 0 || to == 0));
}

struct TabMovedCase { int from; int to; int last; bool allowed; };
class TabMovedTest : public ::testing::TestWithParam<TabMovedCase> {};

TEST_P(TabMovedTest, AllowOrRevertTabMove) {
    auto p = GetParam();
    EXPECT_EQ(tabMoveAllowed(p.from, p.to, p.last), p.allowed)
        << "from=" << p.from << " to=" << p.to << " last=" << p.last;
}

INSTANTIATE_TEST_SUITE_P(TabMovements, TabMovedTest, ::testing::Values(
    // Moving first tab (0) -> revert
    TabMovedCase{0, 2, 5, false},
    TabMovedCase{0, 1, 5, false},
    TabMovedCase{2, 0, 5, false},
    // Moving last tab -> revert
    TabMovedCase{5, 2, 5, false},
    TabMovedCase{2, 5, 5, false},
    TabMovedCase{5, 1, 5, false},
    // Moving within real tabs -> allow
    TabMovedCase{1, 2, 5, true},
    TabMovedCase{2, 3, 5, true},
    TabMovedCase{3, 4, 5, true},
    TabMovedCase{1, 4, 5, true},
    TabMovedCase{2, 2, 5, true},   // no-op move: still allowed
    // Edge: only 2 real tabs (total=3, last=3)
    TabMovedCase{1, 2, 3, true},
    TabMovedCase{0, 1, 3, false},
    TabMovedCase{2, 1, 3, true}
));

// =============================================================================
// SECTION 6 — urlschemehandler.cpp: MIME type splitting
//
// Real code:
//   auto mimeType = QByteArray::fromStdString(item.getMimetype());
//   mimeType = mimeType.split(';')[0];   // strip ";charset=utf-8" etc.
// =============================================================================

std::string splitMimeType(const std::string& raw) {
    auto pos = raw.find(';');
    if (pos == std::string::npos) return raw;
    return raw.substr(0, pos);
}

struct MimeSplitCase { std::string raw; std::string expected; };
class MimeSplitTest : public ::testing::TestWithParam<MimeSplitCase> {};

TEST_P(MimeSplitTest, SplitMimeOnSemicolon) {
    auto p = GetParam();
    EXPECT_EQ(splitMimeType(p.raw), p.expected) << "raw=" << p.raw;
}

INSTANTIATE_TEST_SUITE_P(MimeSplits, MimeSplitTest, ::testing::Values(
    MimeSplitCase{"text/html",                           "text/html"},
    MimeSplitCase{"text/html;charset=utf-8",             "text/html"},
    MimeSplitCase{"text/html; charset=utf-8",            "text/html"},
    MimeSplitCase{"application/javascript",              "application/javascript"},
    MimeSplitCase{"application/javascript;charset=utf-8","application/javascript"},
    MimeSplitCase{"image/png",                           "image/png"},
    MimeSplitCase{"image/jpeg",                          "image/jpeg"},
    MimeSplitCase{"text/css",                            "text/css"},
    MimeSplitCase{"application/json",                    "application/json"},
    MimeSplitCase{"text/plain;charset=utf-8",            "text/plain"},
    MimeSplitCase{"application/xml;charset=utf-8",       "application/xml"},
    MimeSplitCase{"video/mp4",                           "video/mp4"},
    MimeSplitCase{"audio/mpeg",                          "audio/mpeg"},
    MimeSplitCase{"image/svg+xml",                       "image/svg+xml"},
    MimeSplitCase{"font/woff2",                          "font/woff2"},
    MimeSplitCase{"",                                     ""},
    MimeSplitCase{";charset=utf-8",                      ""},  // empty type
    MimeSplitCase{"text/html;charset=utf-8;extra=val",   "text/html"}
));

// =============================================================================
// SECTION 7 — searchbar.cpp: on_currentTitleChanged()
//
// Real code:
//   void SearchBarLineEdit::on_currentTitleChanged(const QString& title) {
//     if (this->hasFocus()) return;
//     if (!title.startsWith("zim://")) {
//       setText(title);   // Show the page title
//     } else {
//       setText("");      // ZIM internal URLs → show blank
//     }
//     m_title = title;
//   }
// =============================================================================

std::string getSearchBarDisplay(const std::string& title) {
    const std::string prefix = "zim://";
    if (title.size() >= 6 && title.compare(0, 6, prefix) == 0)
        return "";        // zim:// URLs become blank in search bar
    return title;         // real page title shown as-is
}

struct SearchBarDisplayCase { std::string title; std::string display; };
class SearchBarDisplayTest : public ::testing::TestWithParam<SearchBarDisplayCase> {};

TEST_P(SearchBarDisplayTest, DisplayTitleInSearchBar) {
    auto p = GetParam();
    EXPECT_EQ(getSearchBarDisplay(p.title), p.display) << "title=" << p.title;
}

INSTANTIATE_TEST_SUITE_P(SearchBarDisplays, SearchBarDisplayTest, ::testing::Values(
    // Non-zim: shown
    SearchBarDisplayCase{"Main Page",              "Main Page"},
    SearchBarDisplayCase{"Wikipedia",              "Wikipedia"},
    SearchBarDisplayCase{"Settings",               "Settings"},
    SearchBarDisplayCase{"",                        ""},
    SearchBarDisplayCase{"TED Talk",               "TED Talk"},
    SearchBarDisplayCase{"Ångström",               "Ångström"},
    SearchBarDisplayCase{"日本語",                  "日本語"},
    SearchBarDisplayCase{"about:blank",            "about:blank"},
    SearchBarDisplayCase{"http://example.com",     "http://example.com"},
    // zim:// internal: blank
    SearchBarDisplayCase{"zim://abc.zim/A/Main",   ""},
    SearchBarDisplayCase{"zim://",                  ""},
    SearchBarDisplayCase{"zim://id/A/Page",         ""},
    SearchBarDisplayCase{"zim://book.zim/A/日本語",  ""},
    SearchBarDisplayCase{"zim://abc123/I/logo.png", ""},
    // case-sensitive: ZIM:// is NOT a zim:// URL
    SearchBarDisplayCase{"ZIM://abc/path",          "ZIM://abc/path"},  // shown as-is
    SearchBarDisplayCase{"Zim://abc/path",           "Zim://abc/path"}
));

// =============================================================================
// SECTION 8 — opdsrequestmanager.cpp: exclude tag "_sw:yes" logic
//
// Real code:
//   QStringList excludeTags("_sw:yes");
//   // Service worker ZIM files are not (yet) supported
// This means books tagged with _sw:yes should be excluded from results.
// =============================================================================

bool hasServiceWorkerTag(const std::string& tags) {
    // tags is semicolon-separated list like "_pictures:yes;_sw:yes"
    std::istringstream ss(tags);
    std::string token;
    while (std::getline(ss, token, ';')) {
        if (token == "_sw:yes") return true;
    }
    return false;
}

struct SwTagCase { std::string tags; bool hasSw; };
class SwTagTest : public ::testing::TestWithParam<SwTagCase> {};

TEST_P(SwTagTest, DetectServiceWorkerTag) {
    auto p = GetParam();
    EXPECT_EQ(hasServiceWorkerTag(p.tags), p.hasSw) << "tags=" << p.tags;
}

INSTANTIATE_TEST_SUITE_P(SwTags, SwTagTest, ::testing::Values(
    SwTagCase{"_sw:yes",                      true},
    SwTagCase{"_pictures:yes;_sw:yes",        true},
    SwTagCase{"_sw:yes;_pictures:yes",        true},
    SwTagCase{"_videos:yes;_sw:yes;_details:yes", true},
    SwTagCase{"_sw:no",                       false},
    SwTagCase{"_pictures:yes",               false},
    SwTagCase{"",                              false},
    SwTagCase{"_videos:yes",                 false},
    SwTagCase{"_pictures:no;_videos:no",     false},
    SwTagCase{"sw:yes",                       false},   // without underscore
    SwTagCase{"_SW:yes",                      false},   // case-sensitive
    SwTagCase{"_sw:YES",                      false}
));

// =============================================================================
// SECTION 9 — Fuzz / adversarial: all logic with edge-case inputs
// Testing robustness — functions should NEVER crash regardless of input
// =============================================================================

const std::vector<std::string> adversarialStrings = {
    "",
    " ",
    "  ",
    "\t",
    "\n",
    "\r\n",
    std::string(1, '\x00'),
    "\x01\x02\x03\x04\x05\x06\x07",
    "null\x00byte",
    "trailing\x00",
    "\x00leading",
    "<script>alert('xss')</script>",
    "javascript:alert(1);",
    "'; DROP TABLE books; --",
    "\" OR 1=1 --",
    "../../etc/passwd",
    "../../../Windows/System32/cmd.exe",
    "/etc/shadow",
    "C:\\Windows\\System32",
    "%00",
    "%2E%2E%2F%2E%2E%2F",
    "javascript:void(0)",
    "data:text/html,<script>",
    std::string(256, 'a'),
    std::string(512, 'x'),
    std::string(1024, 'z'),
    std::string(4096, 'm'),
    std::string(10000, 'Z'),
    std::string(1, char(255)),
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA",
    "\xc3\xa9",           // é UTF-8
    "\xe4\xb8\xad\xe6\x96\x87",  // 中文 UTF-8
    "\xf0\x9f\x98\x80",  // emoji UTF-8
    "\xe0\xa4\xa8\xe0\xa4\xae\xe0\xa4\xb8\xe0\xa5\x8d\xe0\xa4\xa4\xe0\xa5\x87", // नमस्ते
    "\xd0\xbf\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82", // привет
    "\xff\xfe",           // UTF-16 BOM
    "\xef\xbb\xbf",       // UTF-8 BOM
    "\x00\x00\xfe\xff",   // UTF-32 BOM
    "normal text",
    "text with spaces",
    "text\twith\ttabs",
    "text\nwith\nnewlines",
    "text\r\nwith\r\nCRLF",
    "https://example.com?query=<script>",
    "http://127.0.0.1:8080/admin",
    "zim://id/A/Page#<script>",
    "zim://id/I/image.jpg?query=param",
    "{}[]|\\^~`",
    "!@#$%^&*()_+=-",
    "zim://",
    "zim://abc.zim/A/Main_Page",
    ".zim",
    ".meta",
    ".search",
    "/catalog/v2/entries?lang=eng&category=wikipedia",
    "{\"key\": \"value\"}",
    "<!DOCTYPE html><html><body><h1>Test</h1></body></html>",
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>",
    "123.456",
    "-999999",
    "NaN",
    "Infinity",
    "SELECT * FROM users",
    "<img src=x onerror=alert(1)>",
    "\"\"\";---###",
    "//double/slash//",
    "\\\\double\\\\backslash",
    "~root",
    "user@domain.com",
    "192.168.1.1",
    "::1",
    "00:00:00:00:00:00",
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789",
    "_sw:yes",
    "_pictures:yes",
    "lang:eng",
    // --- 40 ADDITIONAL PAYLOADS ---
    "<iframe src='javascript:alert(1)'>",
    "<body onload=alert(1)>",
    "background:url(javascript:alert(1))",
    "http://192.168.0.1/admin/config",
    "http://256.256.256.256",
    "ftp://anonymous:admin@example.com",
    "file:///etc/passwd",
    "gopher://server/1",
    "dict://server:8080/info",
    "ldap://localhost:389/",
    "http://localhost:8080/\\../\\../\\../etc/passwd",
    "http://[::1]/",
    "%0A%0D", // Line feed carriage return urlencoded
    "%252E%252E%252F", // Double urlencoded ../
    "AAAA" "BBBB" "CCCC" "DDDD",
    std::string(8192, '%'),
    "<?php system('id'); ?>",
    "eval(base64_decode('YWxlcnQoMSk='))",
    "\\x3Cscript\\x3Ealert(1)\\x3C/script\\x3E",
    "&#x3C;script&#x3E;alert(1)&#x3C;/script&#x3E;",
    "\"+alert(1)+\"",
    "\\\"+alert(1)+\\\"",
    "<![CDATA[<script>alert('xss');</script>]]>",
    "admin' OR '1'='1",
    "' UNION SELECT NULL, NULL, NULL --",
    "--",
    "#",
    "/*...*/",
    "http://example.com/test?param1=val1&param2=a'b\"c",
    "application/x-www-form-urlencoded",
    "multipart/form-data; boundary=something",
    "text/vnd.wap.wml",
    "application/xhtml+xml",
    "image/webp;q=0.8",
    "__proto__[test]=test",
    "constructor.prototype.test=test",
    "{{ 7 * 7 }}", // Template injection
    "${7*7}",
    "<%= 7*7 %>",
    "a" "\x00" "b" "\x00" "c"
};

class AdversarialRouteTest : public ::testing::TestWithParam<std::string> {};

TEST_P(AdversarialRouteTest, RouteHostNeverCrashes) {
    std::string input = GetParam();
    EXPECT_NO_THROW({
        // routeHost logic
        auto endsWith = [&](const std::string& sfx) {
            return input.size() >= sfx.size() &&
                   input.compare(input.size()-sfx.size(), sfx.size(), sfx) == 0;
        };
        bool isContent = endsWith(".zim");
        bool isMeta    = endsWith(".meta");
        bool isSearch  = endsWith(".search");
        (void)isContent; (void)isMeta; (void)isSearch;
    });
}

INSTANTIATE_TEST_SUITE_P(AdversarialRoute, AdversarialRouteTest,
    ::testing::ValuesIn(adversarialStrings));

class AdversarialPathStripTest : public ::testing::TestWithParam<std::string> {};

TEST_P(AdversarialPathStripTest, PathStripNeverCrashes) {
    std::string input = GetParam();
    EXPECT_NO_THROW({
        std::string r = (!input.empty() && input[0] == '/') ? input.substr(1) : input;
        (void)r;
    });
}

INSTANTIATE_TEST_SUITE_P(AdversarialPathStrip, AdversarialPathStripTest,
    ::testing::ValuesIn(adversarialStrings));

class AdversarialMimeSplitTest : public ::testing::TestWithParam<std::string> {};

TEST_P(AdversarialMimeSplitTest, MimeSplitNeverCrashes) {
    std::string input = GetParam();
    EXPECT_NO_THROW({
        auto pos = input.find(';');
        std::string r = (pos == std::string::npos) ? input : input.substr(0, pos);
        (void)r;
    });
}

INSTANTIATE_TEST_SUITE_P(AdversarialMime, AdversarialMimeSplitTest,
    ::testing::ValuesIn(adversarialStrings));

class AdversarialSearchBarTest : public ::testing::TestWithParam<std::string> {};

TEST_P(AdversarialSearchBarTest, SearchBarDisplayNeverCrashes) {
    std::string input = GetParam();
    EXPECT_NO_THROW({
        bool isZim = (input.size() >= 6 && input.compare(0,6,"zim://") == 0);
        std::string display = isZim ? "" : input;
        (void)display;
    });
}

INSTANTIATE_TEST_SUITE_P(AdversarialSearchBar, AdversarialSearchBarTest,
    ::testing::ValuesIn(adversarialStrings));

class AdversarialSwTagTest : public ::testing::TestWithParam<std::string> {};

TEST_P(AdversarialSwTagTest, SwTagCheckNeverCrashes) {
    std::string input = GetParam();
    EXPECT_NO_THROW({
        std::istringstream ss(input);
        std::string token;
        bool found = false;
        while (std::getline(ss, token, ';'))
            if (token == "_sw:yes") found = true;
        (void)found;
    });
}

INSTANTIATE_TEST_SUITE_P(AdversarialSwTag, AdversarialSwTagTest,
    ::testing::ValuesIn(adversarialStrings));

// =============================================================================
// SECTION 10 — tabbar.cpp: scrollNextTab / scrollPreviousTab (non-wrap)
//
// Real code (scroll = no wrap, clamp at boundary):
//   void scrollNextTab() {
//     setCurrentIndex(index == realTabCount()-1 ? index : index+1);
//   }
//   void scrollPreviousTab() {
//     setCurrentIndex(index <= 0 ? index : index-1);
//   }
// =============================================================================

int scrollNext(int current, int realCount) {
    return (current == realCount - 1) ? current : current + 1;
}

int scrollPrev(int current, int realCount) {
    return (current <= 0) ? current : current - 1;
}

struct ScrollCase { int cur; int realCount; int scrollNextExp; int scrollPrevExp; };
class ScrollTabTest : public ::testing::TestWithParam<ScrollCase> {};

TEST_P(ScrollTabTest, ScrollNextAndPrev) {
    auto p = GetParam();
    EXPECT_EQ(scrollNext(p.cur, p.realCount), p.scrollNextExp)
        << "scrollNext: cur=" << p.cur;
    EXPECT_EQ(scrollPrev(p.cur, p.realCount), p.scrollPrevExp)
        << "scrollPrev: cur=" << p.cur;
}

INSTANTIATE_TEST_SUITE_P(ScrollTabs, ScrollTabTest, ::testing::Values(
    //              cur realCnt  next  prev
    ScrollCase{0,  5,  1,    0},   // first: next=1, prev=0 (clamped)
    ScrollCase{1,  5,  2,    0},
    ScrollCase{2,  5,  3,    1},
    ScrollCase{3,  5,  4,    2},
    ScrollCase{4,  5,  4,    3},   // last: next=4 (clamped), prev=3
    ScrollCase{0,  1,  0,    0},   // single tab: both clamped
    ScrollCase{0,  2,  1,    0},
    ScrollCase{1,  2,  1,    0},
    ScrollCase{5, 10,  6,    4},
    ScrollCase{9, 10,  9,    8}
));

// =============================================================================
// SECTION 11 — tabbar.cpp: Alt+digit shortcut tab index
//
// Real code:
//   const int tabIndex = i == 0 ? 9 : i - 1;
//   if (tabIndex < realTabCount()) setCurrentIndex(tabIndex);
//
// Alt+1 -> index 0, Alt+2 -> index 1, ..., Alt+9 -> index 8, Alt+0 -> index 9
// =============================================================================

int altKeyToTabIndex(int key) {
    return (key == 0) ? 9 : key - 1;
}

struct AltKeyCase { int key; int tabIndex; };
class AltKeyTest : public ::testing::TestWithParam<AltKeyCase> {};

TEST_P(AltKeyTest, AltKeyToTabIndex) {
    auto p = GetParam();
    EXPECT_EQ(altKeyToTabIndex(p.key), p.tabIndex) << "key=" << p.key;
}

INSTANTIATE_TEST_SUITE_P(AltKeys, AltKeyTest, ::testing::Values(
    AltKeyCase{0, 9},   // Alt+0 -> last (index 9)
    AltKeyCase{1, 0},   // Alt+1 -> first
    AltKeyCase{2, 1},
    AltKeyCase{3, 2},
    AltKeyCase{4, 3},
    AltKeyCase{5, 4},
    AltKeyCase{6, 5},
    AltKeyCase{7, 6},
    AltKeyCase{8, 7},
    AltKeyCase{9, 8}
));

// =============================================================================
// SECTION 12 — urlschemehandler.cpp: MIME type detection via file extension
// Mirrors the getMimetype() results from libzim, commonly encountered types.
// Test that our mock ZIP detection mirrors real kiwix content.
// =============================================================================

std::string getMimeByExtension(const std::string& path) {
    static const std::map<std::string,std::string> mimes = {
        {"html","text/html"}, {"htm","text/html"},
        {"css","text/css"}, {"js","application/javascript"},
        {"json","application/json"}, {"png","image/png"},
        {"jpg","image/jpeg"}, {"jpeg","image/jpeg"},
        {"gif","image/gif"}, {"svg","image/svg+xml"},
        {"ico","image/x-icon"}, {"pdf","application/pdf"},
        {"txt","text/plain"}, {"xml","application/xml"},
        {"webp","image/webp"}, {"mp4","video/mp4"},
        {"webm","video/webm"}, {"mp3","audio/mpeg"},
        {"ogg","audio/ogg"}, {"woff","font/woff"},
        {"woff2","font/woff2"},
    };
    auto pos = path.rfind('.');
    if (pos == std::string::npos) return "application/octet-stream";
    std::string ext = path.substr(pos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    auto it = mimes.find(ext);
    return (it != mimes.end()) ? it->second : "application/octet-stream";
}

struct MimeExtCase { std::string path; std::string expected; };
class MimeExtTest : public ::testing::TestWithParam<MimeExtCase> {};

TEST_P(MimeExtTest, DetectMimeByExtension) {
    auto p = GetParam();
    EXPECT_EQ(getMimeByExtension(p.path), p.expected) << "path=" << p.path;
}

INSTANTIATE_TEST_SUITE_P(MimeExts, MimeExtTest, ::testing::Values(
    MimeExtCase{"index.html",       "text/html"},
    MimeExtCase{"style.css",        "text/css"},
    MimeExtCase{"app.js",           "application/javascript"},
    MimeExtCase{"data.json",        "application/json"},
    MimeExtCase{"image.png",        "image/png"},
    MimeExtCase{"photo.jpg",        "image/jpeg"},
    MimeExtCase{"photo.jpeg",       "image/jpeg"},
    MimeExtCase{"anim.gif",         "image/gif"},
    MimeExtCase{"logo.svg",         "image/svg+xml"},
    MimeExtCase{"fav.ico",          "image/x-icon"},
    MimeExtCase{"doc.pdf",          "application/pdf"},
    MimeExtCase{"readme.txt",       "text/plain"},
    MimeExtCase{"feed.xml",         "application/xml"},
    MimeExtCase{"img.webp",         "image/webp"},
    MimeExtCase{"video.mp4",        "video/mp4"},
    MimeExtCase{"video.webm",       "video/webm"},
    MimeExtCase{"audio.mp3",        "audio/mpeg"},
    MimeExtCase{"audio.ogg",        "audio/ogg"},
    MimeExtCase{"font.woff",        "font/woff"},
    MimeExtCase{"font.woff2",       "font/woff2"},
    MimeExtCase{"image.PNG",        "image/png"},   // uppercase
    MimeExtCase{"style.CSS",        "text/css"},
    MimeExtCase{"noextension",      "application/octet-stream"},
    MimeExtCase{"",                  "application/octet-stream"},
    MimeExtCase{"file.zim",         "application/octet-stream"},
    MimeExtCase{"file.unknown",     "application/octet-stream"},
    MimeExtCase{"/path/index.html", "text/html"},
    MimeExtCase{"deep/file.js",     "application/javascript"},
    MimeExtCase{"file.tar.gz",      "application/octet-stream"}
));

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
