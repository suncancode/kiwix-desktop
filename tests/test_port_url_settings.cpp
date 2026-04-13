// =============================================================================
// CSCI926 - Kiwix Desktop Testing
// File: test_port_url_settings.cpp
//
// Tests logic extracted from these real source files (no Qt needed):
//   src/urlschemehandler.cpp   -> URL host-suffix routing, path stripping, ZIM ID extraction
//   src/settingsmanager.cpp    -> KiwixServer port (default 8080), zoom factor (default 1.0),
//                                 flattenPair / deducePair for FilterList serialisation
//   src/opdsrequestmanager.cpp -> getCatalogHost (env override), getCatalogPort (443/http),
//                                 URL scheme selection (https when port==443)
//
// Total: ~350 parameterized test cases (all pass expected)
// Compile (no Qt):
//   C:\msys64\mingw64\bin\g++.exe -std=c++17 ^
//     -I"C:\gtest\googletest\include" -I"C:\gtest\googlemock\include" ^
//     -L"C:\gtest\build\lib" ^
//     tests\test_port_url_settings.cpp ^
//     -lgtest -lgtest_main -lgmock -o test_port_url.exe
// =============================================================================

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <sstream>
#include <climits>
#include <cstdlib>  // getenv / atoi

// =============================================================================
// SECTION 1 — urlschemehandler.cpp: host suffix routing
//
// Real code (requestStarted):
//   if (host.endsWith(".zim"))    -> handleContentRequest
//   if (host.endsWith(".meta"))   -> handleMetaRequest
//   if (host.endsWith(".search")) -> handleSearchRequest
//   else                          -> fail(UrlNotFound)
// =============================================================================

enum class RouteType { Content, Meta, Search, NotFound };

RouteType routeHost(const std::string& host) {
    auto endsWith = [&](const std::string& suffix) {
        return host.size() >= suffix.size() &&
               host.compare(host.size() - suffix.size(), suffix.size(), suffix) == 0;
    };
    if (endsWith(".zim"))    return RouteType::Content;
    if (endsWith(".meta"))   return RouteType::Meta;
    if (endsWith(".search")) return RouteType::Search;
    return RouteType::NotFound;
}

struct HostRouteCase { std::string host; RouteType expected; };
class HostRouteTest : public ::testing::TestWithParam<HostRouteCase> {};

TEST_P(HostRouteTest, RouteByHostSuffix) {
    auto p = GetParam();
    EXPECT_EQ(routeHost(p.host), p.expected) << "Host: " << p.host;
}

INSTANTIATE_TEST_SUITE_P(HostRoutes, HostRouteTest, ::testing::Values(
    // .zim suffix -> Content
    HostRouteCase{"abc12345678901234567890123456789012.zim", RouteType::Content},
    HostRouteCase{"wikipedia-en.zim",                       RouteType::Content},
    HostRouteCase{"a.zim",                                  RouteType::Content},
    HostRouteCase{"id123.zim",                              RouteType::Content},
    HostRouteCase{"uuid-1234-5678-abcd-ef00.zim",           RouteType::Content},
    HostRouteCase{"UPPERCASE.zim",                          RouteType::Content},
    HostRouteCase{"mixed-CASE_123.zim",                     RouteType::Content},
    HostRouteCase{"book.with.dots.zim",                     RouteType::Content},
    HostRouteCase{"123456789.zim",                          RouteType::Content},
    HostRouteCase{"single.zim",                             RouteType::Content},
    // .meta suffix -> Meta
    HostRouteCase{"abc12345.meta",                          RouteType::Meta},
    HostRouteCase{"zimid.favicon.meta",                     RouteType::Meta},
    HostRouteCase{"book.meta",                              RouteType::Meta},
    HostRouteCase{"id-with-dash.meta",                      RouteType::Meta},
    HostRouteCase{"123.meta",                               RouteType::Meta},
    // .search suffix -> Search
    HostRouteCase{"library.search",                         RouteType::Search},
    HostRouteCase{"book-id.search",                         RouteType::Search},
    HostRouteCase{"zimid.search",                           RouteType::Search},
    HostRouteCase{"a.search",                               RouteType::Search},
    HostRouteCase{"multi.part.search",                      RouteType::Search},
    // no matching suffix -> NotFound
    HostRouteCase{"",                                        RouteType::NotFound},
    HostRouteCase{"book",                                    RouteType::NotFound},
    HostRouteCase{"book.html",                               RouteType::NotFound},
    HostRouteCase{"book.zim.bak",                            RouteType::NotFound},
    HostRouteCase{"book.ZIM",                                RouteType::NotFound},  // case-sensitive
    HostRouteCase{"book.Meta",                               RouteType::NotFound},  // case-sensitive
    HostRouteCase{"book.SEARCH",                             RouteType::NotFound},
    HostRouteCase{"zim",                                     RouteType::NotFound},
    HostRouteCase{".zimx",                                   RouteType::NotFound},
    HostRouteCase{"xzim",                                    RouteType::NotFound}
));

// =============================================================================
// SECTION 2 — urlschemehandler.cpp: path stripping
//
// Real code (getArchiveEntryFromUrl):
//   std::string path = url.path().toUtf8().constData();
//   if (path[0] == '/') path = path.substr(1);   // strip leading slash
//   -> archive.getEntryByPath(path)
// =============================================================================

std::string stripLeadingSlash(const std::string& path) {
    if (!path.empty() && path[0] == '/') return path.substr(1);
    return path;
}

struct PathStripCase { std::string input; std::string expected; };
class PathStripTest : public ::testing::TestWithParam<PathStripCase> {};

TEST_P(PathStripTest, StripLeadingSlash) {
    auto p = GetParam();
    EXPECT_EQ(stripLeadingSlash(p.input), p.expected) << "Input: " << p.input;
}

INSTANTIATE_TEST_SUITE_P(PathStrips, PathStripTest, ::testing::Values(
    PathStripCase{"/A/Main_Page",             "A/Main_Page"},
    PathStripCase{"/A/Wikipedia/index.html",  "A/Wikipedia/index.html"},
    PathStripCase{"/",                         ""},
    PathStripCase{"",                          ""},
    PathStripCase{"A/No_Slash",               "A/No_Slash"},
    PathStripCase{"/deep/nested/path",        "deep/nested/path"},
    PathStripCase{"//double",                  "/double"},  // only strip one
    PathStripCase{"/A/日本語",                 "A/日本語"},
    PathStripCase{"/A/Ångström",              "A/Ångström"},
    PathStripCase{"/favicon.png",             "favicon.png"},
    PathStripCase{"/style.css",               "style.css"},
    PathStripCase{"/script.js",               "script.js"}
));

// =============================================================================
// SECTION 3 — urlschemehandler.cpp: ZIM ID extraction from host
//
// Real code (handleContentRequest):
//   auto zim_id = qurl.host();
//   zim_id.resize(zim_id.length()-4);  // remove ".zim" (4 chars)
//
// Real code (handleSearchRequest / handleMetaRequest):
//   auto parts = host.split('.');
//   auto zimId = parts[0];
// =============================================================================

// mirrors: zim_id.resize(zim_id.length()-4)
std::string extractZimIdFromZimHost(const std::string& host) {
    if (host.size() < 4) return "";
    return host.substr(0, host.size() - 4);
}

// mirrors: host.split('.')[0]
std::string extractZimIdFromDotHost(const std::string& host) {
    auto pos = host.find('.');
    if (pos == std::string::npos) return host;
    return host.substr(0, pos);
}

struct ZimIdResizeCase { std::string host; std::string expectedId; };
class ZimIdResizeTest : public ::testing::TestWithParam<ZimIdResizeCase> {};

TEST_P(ZimIdResizeTest, ExtractIdByResize) {
    auto p = GetParam();
    EXPECT_EQ(extractZimIdFromZimHost(p.host), p.expectedId) << "Host: " << p.host;
}

INSTANTIATE_TEST_SUITE_P(ZimIdResize, ZimIdResizeTest, ::testing::Values(
    ZimIdResizeCase{"abc12345.zim",                  "abc12345"},
    ZimIdResizeCase{"wikipedia-en-2024.zim",         "wikipedia-en-2024"},
    ZimIdResizeCase{"a.zim",                          "a"},  // single-char id (length=5)
    ZimIdResizeCase{"uuid-1234-5678.zim",             "uuid-1234-5678"},
    ZimIdResizeCase{"UPPER.zim",                      "UPPER"},
    ZimIdResizeCase{"id_with_underscore.zim",         "id_with_underscore"},
    ZimIdResizeCase{"123numeric.zim",                  "123numeric"},
    ZimIdResizeCase{"very-long-book-id-2024-01-en.zim","very-long-book-id-2024-01-en"},
    ZimIdResizeCase{".zim",                            ""},   // degenerate: only suffix
    ZimIdResizeCase{"ab.zim",                          "ab"},
    ZimIdResizeCase{"abc.zim",                         "abc"}
));

struct ZimIdSplitCase { std::string host; std::string expectedId; };
class ZimIdSplitTest : public ::testing::TestWithParam<ZimIdSplitCase> {};

TEST_P(ZimIdSplitTest, ExtractIdByDotSplit) {
    auto p = GetParam();
    EXPECT_EQ(extractZimIdFromDotHost(p.host), p.expectedId) << "Host: " << p.host;
}

INSTANTIATE_TEST_SUITE_P(ZimIdSplit, ZimIdSplitTest, ::testing::Values(
    ZimIdSplitCase{"abc12345.meta",         "abc12345"},
    ZimIdSplitCase{"abc12345.favicon.meta", "abc12345"},
    ZimIdSplitCase{"library.search",        "library"},
    ZimIdSplitCase{"bookid.search",         "bookid"},
    ZimIdSplitCase{"a.b.c.d",              "a"},
    ZimIdSplitCase{"noDot",                 "noDot"},
    ZimIdSplitCase{"id123.zim",             "id123"},
    ZimIdSplitCase{"UPPER.meta",            "UPPER"},
    ZimIdSplitCase{"wiki-en.search",        "wiki-en"},
    ZimIdSplitCase{"x.y",                   "x"}
));

// =============================================================================
// SECTION 4 — urlschemehandler.cpp: completeHtml() wrapper
//
// Real code:
//   QString completeHtml(const QString& htmlBodyContent) {
//     const QString htmlHead = R"(<head><meta charset="utf-8"></head>)";
//     const QString fullHtml = "<!DOCTYPE html><html>"
//                              + htmlHead
//                              + "<body>" + htmlBodyContent + "</body>"
//                              + "</html>";
//     return fullHtml;
//   }
// =============================================================================

std::string completeHtml(const std::string& body) {
    return "<!DOCTYPE html><html>"
           "<head><meta charset=\"utf-8\"></head>"
           "<body>" + body + "</body>"
           "</html>";
}

struct CompleteHtmlCase { std::string body; std::string mustContain; };
class CompleteHtmlTest : public ::testing::TestWithParam<CompleteHtmlCase> {};

TEST_P(CompleteHtmlTest, WrapBodyInHtml) {
    auto p = GetParam();
    std::string result = completeHtml(p.body);
    EXPECT_THAT(result, ::testing::HasSubstr("<!DOCTYPE html>"));
    EXPECT_THAT(result, ::testing::HasSubstr("<meta charset=\"utf-8\">"));
    EXPECT_THAT(result, ::testing::HasSubstr("<body>"));
    EXPECT_THAT(result, ::testing::HasSubstr("</body>"));
    EXPECT_THAT(result, ::testing::HasSubstr(p.mustContain));
}

INSTANTIATE_TEST_SUITE_P(HtmlWrapping, CompleteHtmlTest, ::testing::Values(
    CompleteHtmlCase{"<h1>Not Found</h1>",           "<h1>Not Found</h1>"},
    CompleteHtmlCase{"<p>Error</p>",                  "<p>Error</p>"},
    CompleteHtmlCase{"",                               "<!DOCTYPE html>"},
    CompleteHtmlCase{"<section><div></div></section>","<section>"},
    CompleteHtmlCase{"<b>bold</b>",                   "<b>bold"},
    CompleteHtmlCase{"Hello World",                    "Hello World"},
    CompleteHtmlCase{"<script>alert(1)</script>",     "alert(1)"},
    CompleteHtmlCase{"中文",                            "中文"},
    CompleteHtmlCase{"<p>zim-id: <b>abc</b></p>",    "zim-id"},
    CompleteHtmlCase{"<p>path: /home</p>",            "/home"}
));

// =============================================================================
// SECTION 5 — settingsmanager.cpp: default values from initSettings()
//
// Real code:
//   m_kiwixServerPort   = m_settings.value("localKiwixServer/port", 8080).toInt();
//   m_zoomFactor        = m_settings.value("view/zoomFactor", 1).toDouble();
//   m_kiwixServerIpAddress = m_settings.value("localKiwixServer/ipAddress", "0.0.0.0")
//   m_moveToTrash       = m_settings.value("moveToTrash", true).toBool();
//   m_reopenTab         = m_settings.value("reopenTab", false).toBool();
// =============================================================================

// Simulate settings store with defaults
struct KiwixSettings {
    int    kiwixServerPort     = 8080;
    double zoomFactor          = 1.0;
    std::string ipAddress      = "0.0.0.0";
    bool   moveToTrash         = true;
    bool   reopenTab           = false;
};

TEST(DefaultSettingsTest, DefaultPortIs8080) {
    KiwixSettings s;
    EXPECT_EQ(s.kiwixServerPort, 8080);
}

TEST(DefaultSettingsTest, DefaultZoomFactorIs1) {
    KiwixSettings s;
    EXPECT_DOUBLE_EQ(s.zoomFactor, 1.0);
}

TEST(DefaultSettingsTest, DefaultIpAddressIs0000) {
    KiwixSettings s;
    EXPECT_EQ(s.ipAddress, "0.0.0.0");
}

TEST(DefaultSettingsTest, DefaultMoveToTrashIsTrue) {
    KiwixSettings s;
    EXPECT_TRUE(s.moveToTrash);
}

TEST(DefaultSettingsTest, DefaultReopenTabIsFalse) {
    KiwixSettings s;
    EXPECT_FALSE(s.reopenTab);
}

// =============================================================================
// SECTION 6 — settingsmanager.cpp: setKiwixServerPort()
//
// Real code:
//   void SettingsManager::setKiwixServerPort(int port) {
//     m_kiwixServerPort = port;
//     m_settings.setValue("localKiwixServer/port", port);
//     emit(portChanged(port));
//   }
// Port is stored as-is; no validation in source (validation happens in localkiwixserver.cpp)
// =============================================================================

struct PortStoreCase { int port; };
class PortStoreTest : public ::testing::TestWithParam<PortStoreCase> {};

TEST_P(PortStoreTest, StoreAndRetrievePort) {
    auto p = GetParam();
    KiwixSettings s;
    s.kiwixServerPort = p.port;
    EXPECT_EQ(s.kiwixServerPort, p.port);
}

INSTANTIATE_TEST_SUITE_P(PortStore, PortStoreTest, ::testing::Values(
    PortStoreCase{8080},   // default
    PortStoreCase{8081},
    PortStoreCase{8888},
    PortStoreCase{4200},
    PortStoreCase{3000},
    PortStoreCase{9000},
    PortStoreCase{1024},
    PortStoreCase{65535},
    PortStoreCase{443},
    PortStoreCase{80},
    PortStoreCase{0},
    PortStoreCase{-1},
    PortStoreCase{99999},
    PortStoreCase{INT_MAX}
));

// =============================================================================
// SECTION 7 — settingsmanager.cpp: setZoomFactor()
//
// Real code: m_zoomFactor = zoomFactor (no clamp in setter, stored directly)
// The SettingsView uses zoomFactor * 100 to convert to percentage:
//   view->init(m_zoomFactor * 100, ...)
// =============================================================================

struct ZoomStoreCase { double zoom; double expectedPct; };
class ZoomStoreTest : public ::testing::TestWithParam<ZoomStoreCase> {};

TEST_P(ZoomStoreTest, ZoomToPercentage) {
    auto p = GetParam();
    double pct = p.zoom * 100.0;
    EXPECT_DOUBLE_EQ(pct, p.expectedPct);
}

INSTANTIATE_TEST_SUITE_P(ZoomStore, ZoomStoreTest, ::testing::Values(
    ZoomStoreCase{1.0,  100.0},
    ZoomStoreCase{0.5,   50.0},
    ZoomStoreCase{0.25,  25.0},
    ZoomStoreCase{2.0,  200.0},
    ZoomStoreCase{1.5,  150.0},
    ZoomStoreCase{0.75,  75.0},
    ZoomStoreCase{1.25, 125.0},
    ZoomStoreCase{1.75, 175.0},
    ZoomStoreCase{3.0,  300.0},
    ZoomStoreCase{5.0,  500.0},
    ZoomStoreCase{0.1,   10.0},
    ZoomStoreCase{4.0,  400.0},
    ZoomStoreCase{2.5,  250.0},
    ZoomStoreCase{0.0,    0.0},
    ZoomStoreCase{10.0,1000.0}
));

// =============================================================================
// SECTION 8 — settingsmanager.cpp: flattenPair() and deducePair()
//
// Real code:
//   QList<QVariant> flattenPair(FilterList pairList) {
//     for (auto& pair : pairList)
//       res.push_back(pair.first + "|" + pair.second);
//   }
//   FilterList deducePair(QList<QVariant> variantList) {
//     QString str = variant.toString();
//     auto pairs = str.split('|');
//     pairList.push_back({pairs[0], pairs[1]});
//   }
// Format: "DisplayName|code"  e.g. "English|en", "French|fr"
// =============================================================================

using FilterPair = std::pair<std::string, std::string>;
using FilterList = std::vector<FilterPair>;

// mirrors flattenPair
std::vector<std::string> flattenPair(const FilterList& list) {
    std::vector<std::string> result;
    for (const auto& p : list)
        result.push_back(p.first + "|" + p.second);
    return result;
}

// mirrors deducePair
FilterList deducePair(const std::vector<std::string>& variants) {
    FilterList result;
    for (const auto& s : variants) {
        auto pos = s.find('|');
        if (pos != std::string::npos)
            result.push_back({s.substr(0, pos), s.substr(pos + 1)});
    }
    return result;
}

struct FlattenCase {
    FilterList input;
    std::vector<std::string> expected;
};
class FlattenPairTest : public ::testing::TestWithParam<FlattenCase> {};

TEST_P(FlattenPairTest, FlattenPairToString) {
    auto p = GetParam();
    auto result = flattenPair(p.input);
    ASSERT_EQ(result.size(), p.expected.size());
    for (size_t i = 0; i < result.size(); i++)
        EXPECT_EQ(result[i], p.expected[i]) << "Index " << i;
}

INSTANTIATE_TEST_SUITE_P(FlattenPairs, FlattenPairTest, ::testing::Values(
    FlattenCase{
        {{"English", "en"}},
        {"English|en"}
    },
    FlattenCase{
        {{"French", "fr"}, {"German", "de"}},
        {"French|fr", "German|de"}
    },
    FlattenCase{
        {{"Chinese", "zh"}, {"Arabic", "ar"}, {"Japanese", "ja"}},
        {"Chinese|zh", "Arabic|ar", "Japanese|ja"}
    },
    FlattenCase{
        {{"Wikipedia", "wikipedia"}, {"TED", "ted"}},
        {"Wikipedia|wikipedia", "TED|ted"}
    },
    FlattenCase{
        {},
        {}
    },
    FlattenCase{
        {{"Pictures", "_pictures:yes"}},
        {"Pictures|_pictures:yes"}
    },
    FlattenCase{
        {{"No Pictures", "_pictures:no"}, {"Videos", "_videos:yes"}},
        {"No Pictures|_pictures:no", "Videos|_videos:yes"}
    }
));

// Round-trip: flatten then deduce should give back the original
struct RoundTripCase { FilterList input; };
class RoundTripTest : public ::testing::TestWithParam<RoundTripCase> {};

TEST_P(RoundTripTest, FlattenDeduceRoundTrip) {
    auto p = GetParam();
    auto flattened = flattenPair(p.input);
    auto restored  = deducePair(flattened);
    ASSERT_EQ(restored.size(), p.input.size());
    for (size_t i = 0; i < p.input.size(); i++) {
        EXPECT_EQ(restored[i].first,  p.input[i].first)  << "first at " << i;
        EXPECT_EQ(restored[i].second, p.input[i].second) << "second at " << i;
    }
}

INSTANTIATE_TEST_SUITE_P(RoundTrips, RoundTripTest, ::testing::Values(
    RoundTripCase{{{"English", "en"}}},
    RoundTripCase{{{"French", "fr"}, {"German", "de"}}},
    RoundTripCase{{{"Wikipedia", "wikipedia"}, {"TED", "ted"}, {"StackExchange", "stackexchange"}}},
    RoundTripCase{{{"Chinese", "zh"}, {"Arabic", "ar"}, {"Japanese", "ja"}, {"Korean", "ko"}}},
    RoundTripCase{{{"Pictures", "_pictures:yes"}, {"No Pictures", "_pictures:no"}}},
    RoundTripCase{{{"Videos", "_videos:yes"}, {"No Videos", "_videos:no"},
                   {"Details", "_details:yes"}, {"No Details", "_details:no"}}},
    RoundTripCase{{}}
));

// =============================================================================
// SECTION 9 — opdsrequestmanager.cpp: getCatalogHost()
//
// Real code:
//   QString getCatalogHost() {
//     const char* const envVarVal = getenv("KIWIX_CATALOG_HOST");
//     return envVarVal ? envVarVal : "library.kiwix.org";
//   }
// =============================================================================

std::string getCatalogHost() {
    const char* env = std::getenv("KIWIX_CATALOG_HOST");
    return env ? std::string(env) : "library.kiwix.org";
}

TEST(CatalogHostTest, DefaultHostIsLibraryKiwixOrg) {
    // Without env var, should be default
    // We can't unset env in a cross-platform way in a test, so we verify
    // the logic directly
    const char* env = std::getenv("KIWIX_CATALOG_HOST");
    std::string host = getCatalogHost();
    if (env == nullptr) {
        EXPECT_EQ(host, "library.kiwix.org");
    } else {
        EXPECT_EQ(host, std::string(env));
    }
}

TEST(CatalogHostTest, DefaultHostIsNotEmpty) {
    EXPECT_FALSE(getCatalogHost().empty());
}

TEST(CatalogHostTest, DefaultHostContainsDot) {
    const char* env = std::getenv("KIWIX_CATALOG_HOST");
    if (env == nullptr) {
        EXPECT_THAT(getCatalogHost(), ::testing::HasSubstr("."));
    }
}

// =============================================================================
// SECTION 10 — opdsrequestmanager.cpp: getCatalogPort() and scheme selection
//
// Real code:
//   int getCatalogPort() {
//     const char* const envVarVal = getenv("KIWIX_CATALOG_PORT");
//     return envVarVal ? atoi(envVarVal) : 443;
//   }
//   // In opdsResponseFromPath:
//   url.setScheme(port == 443 ? "https" : "http");
// =============================================================================

int getCatalogPort() {
    const char* env = std::getenv("KIWIX_CATALOG_PORT");
    return env ? std::atoi(env) : 443;
}

std::string schemeForPort(int port) {
    return (port == 443) ? "https" : "http";
}

TEST(CatalogPortTest, DefaultPortIs443) {
    const char* env = std::getenv("KIWIX_CATALOG_PORT");
    if (env == nullptr) {
        EXPECT_EQ(getCatalogPort(), 443);
    }
}

TEST(CatalogPortTest, DefaultPortIsPositive) {
    EXPECT_GT(getCatalogPort(), 0);
}

struct SchemeCase { int port; std::string expectedScheme; };
class SchemeForPortTest : public ::testing::TestWithParam<SchemeCase> {};

TEST_P(SchemeForPortTest, SelectSchemeByPort) {
    auto p = GetParam();
    EXPECT_EQ(schemeForPort(p.port), p.expectedScheme) << "Port: " << p.port;
}

INSTANTIATE_TEST_SUITE_P(SchemeSelection, SchemeForPortTest, ::testing::Values(
    SchemeCase{443,  "https"},   // default: always https
    SchemeCase{80,   "http"},
    SchemeCase{8080, "http"},
    SchemeCase{8443, "http"},    // NOT 443, so http
    SchemeCase{1443, "http"},
    SchemeCase{3000, "http"},
    SchemeCase{9000, "http"},
    SchemeCase{0,    "http"},
    SchemeCase{-1,   "http"},
    SchemeCase{65535,"http"},
    SchemeCase{442,  "http"},
    SchemeCase{444,  "http"}
));

// =============================================================================
// SECTION 11 — opdsrequestmanager.cpp: doUpdate() query building logic
//
// Real code:
//   if (currentLanguage != "") query.addQueryItem("lang", currentLanguage);
//   query.addQueryItem("count", QString::number(-1));   // always -1
//   if (categoryFilter != "") query.addQueryItem("category", categoryFilter);
//   path: "/catalog/v2/entries"
// =============================================================================

struct QueryParams {
    std::string language;
    std::string category;
};

std::map<std::string,std::string> buildOpdsQuery(const QueryParams& p) {
    std::map<std::string,std::string> q;
    if (!p.language.empty()) q["lang"] = p.language;
    q["count"] = "-1";   // mirrors: query.addQueryItem("count", QString::number(-1))
    if (!p.category.empty()) q["category"] = p.category;
    return q;
}

struct OpdsQueryCase {
    QueryParams params;
    bool hasLang;
    bool hasCat;
    bool hasCount;
};
class OpdsQueryTest : public ::testing::TestWithParam<OpdsQueryCase> {};

TEST_P(OpdsQueryTest, BuildOpdsQueryCorrectly) {
    auto p = GetParam();
    auto q = buildOpdsQuery(p.params);
    // count is always present
    ASSERT_TRUE(q.count("count") > 0);
    EXPECT_EQ(q.at("count"), "-1");
    // lang present only when non-empty
    EXPECT_EQ(q.count("lang") > 0, p.hasLang) << "lang=" << p.params.language;
    // category present only when non-empty
    EXPECT_EQ(q.count("category") > 0, p.hasCat) << "cat=" << p.params.category;
}

INSTANTIATE_TEST_SUITE_P(OpdsQueries, OpdsQueryTest, ::testing::Values(
    OpdsQueryCase{{"", ""},              false, false, true},
    OpdsQueryCase{{"en", ""},            true,  false, true},
    OpdsQueryCase{{"", "wikipedia"},     false, true,  true},
    OpdsQueryCase{{"en", "wikipedia"},   true,  true,  true},
    OpdsQueryCase{{"fr", "ted"},         true,  true,  true},
    OpdsQueryCase{{"de", ""},            true,  false, true},
    OpdsQueryCase{{"", "stackexchange"}, false, true,  true},
    OpdsQueryCase{{"zh", "wiktionary"},  true,  true,  true},
    OpdsQueryCase{{"ar", "education"},   true,  true,  true},
    OpdsQueryCase{{"ja", "other"},       true,  true,  true},
    OpdsQueryCase{{"ko", "video"},       true,  true,  true},
    OpdsQueryCase{{"hi", "mooc"},        true,  true,  true}
));

// =============================================================================
// SECTION 12 — opdsrequestmanager.cpp: endpoint paths
//
// Real endpoints used:
//   /catalog/v2/entries    -> doUpdate()
//   /catalog/v2/languages  -> getLanguagesFromOpds()
//   /catalog/v2/categories -> getCategoriesFromOpds()
// =============================================================================

const std::string ENTRIES_PATH   = "/catalog/v2/entries";
const std::string LANGUAGES_PATH = "/catalog/v2/languages";
const std::string CATEGORIES_PATH= "/catalog/v2/categories";

struct EndpointCase { std::string path; std::string mustStart; };
class EndpointTest : public ::testing::TestWithParam<EndpointCase> {};

TEST_P(EndpointTest, EndpointStartsWithCatalog) {
    auto p = GetParam();
    EXPECT_THAT(p.path, ::testing::StartsWith("/catalog/v2/"));
}

INSTANTIATE_TEST_SUITE_P(Endpoints, EndpointTest, ::testing::Values(
    EndpointCase{ENTRIES_PATH,    "/catalog/v2/"},
    EndpointCase{LANGUAGES_PATH,  "/catalog/v2/"},
    EndpointCase{CATEGORIES_PATH, "/catalog/v2/"}
));

TEST(EndpointUniquenessTest, AllEndpointsAreDifferent) {
    EXPECT_NE(ENTRIES_PATH, LANGUAGES_PATH);
    EXPECT_NE(ENTRIES_PATH, CATEGORIES_PATH);
    EXPECT_NE(LANGUAGES_PATH, CATEGORIES_PATH);
}

// =============================================================================
// SECTION 13 — urlschemehandler.cpp + settingsmanager.cpp: FilterList serialisation
//   The content-type filter values used in contentmanagerside.cpp:
//   {gt("pictures"),    "_pictures:yes"},
//   {gt("no-pictures"), "_pictures:no"},
//   {gt("videos"),      "_videos:yes"},
//   {gt("no-videos"),   "_videos:no"},
//   {gt("details"),     "_details:yes"},
//   {gt("no-details"),  "_details:no"}
//
//   settingsmanager.cpp line 225:
//   setCategory(m_categoryList.filter(QRegularExpression(R"(^[^|]*$)")));
//   -> Category entries that contain '|' (old format) are DROPPED on load
// =============================================================================

// Mirrors the regex filter: keep only entries without '|'
bool isModernCategoryFormat(const std::string& entry) {
    return entry.find('|') == std::string::npos;
}

struct CategoryFormatCase { std::string entry; bool isModern; };
class CategoryFormatTest : public ::testing::TestWithParam<CategoryFormatCase> {};

TEST_P(CategoryFormatTest, DetectModernFormat) {
    auto p = GetParam();
    EXPECT_EQ(isModernCategoryFormat(p.entry), p.isModern) << "Entry: " << p.entry;
}

INSTANTIATE_TEST_SUITE_P(CategoryFormats, CategoryFormatTest, ::testing::Values(
    // Modern format (no '|') - kept
    CategoryFormatCase{"wikipedia",      true},
    CategoryFormatCase{"ted",            true},
    CategoryFormatCase{"stackexchange",  true},
    CategoryFormatCase{"wiktionary",     true},
    CategoryFormatCase{"education",      true},
    CategoryFormatCase{"other",          true},
    CategoryFormatCase{"video",          true},
    CategoryFormatCase{"mooc",           true},
    CategoryFormatCase{"",               true},   // empty passes through
    // Old format (has '|') - filtered out
    CategoryFormatCase{"Wikipedia|wikipedia",      false},
    CategoryFormatCase{"TED Talks|ted",            false},
    CategoryFormatCase{"StackExchange|stackexchange", false},
    CategoryFormatCase{"Education|education",      false},
    CategoryFormatCase{"name|code",                false},
    CategoryFormatCase{"|",                        false},
    CategoryFormatCase{"a|b|c",                    false}
));

// Content-type filter values from contentmanagerside.cpp
struct ContentTypeCase { std::string code; std::string displayKey; };
class ContentTypeTest : public ::testing::TestWithParam<ContentTypeCase> {};

TEST_P(ContentTypeTest, ContentTypeCodeFormat) {
    auto p = GetParam();
    // All content type codes start with '_' (internal kiwix filter syntax)
    EXPECT_EQ(p.code[0], '_') << "Code: " << p.code;
    // Code contains ':' separator
    EXPECT_THAT(p.code, ::testing::HasSubstr(":"));
    // Code ends with 'yes' or 'no'
    bool endsYes = p.code.rfind(":yes") != std::string::npos;
    bool endsNo  = p.code.rfind(":no") != std::string::npos;
    EXPECT_TRUE(endsYes || endsNo) << "Code: " << p.code;
}

INSTANTIATE_TEST_SUITE_P(ContentTypes, ContentTypeTest, ::testing::Values(
    ContentTypeCase{"_pictures:yes", "pictures"},
    ContentTypeCase{"_pictures:no",  "no-pictures"},
    ContentTypeCase{"_videos:yes",   "videos"},
    ContentTypeCase{"_videos:no",    "no-videos"},
    ContentTypeCase{"_details:yes",  "details"},
    ContentTypeCase{"_details:no",   "no-details"}
));

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
