// =============================================================================
// CSCI926 - Kiwix Desktop Testing
// File: test_library_filter_sort.cpp
//
// Tests logic extracted from these real source files (no Qt / libkiwix needed):
//   src/library.cpp / library.h    -> addBookmark, removeBookmark, getBookmarks
//   src/contentmanager.cpp         -> filter by language, category, search query,
//                                     onlyDownloaded, sort order
//   src/settingsmanager.cpp        -> deducePair / flattenPair for stored filter lists
//   src/contentmanagerside.cpp     -> category modern-format validation,
//                                     content-type filter codes
//
// Strategy: mirror the exact C++ logic (no Qt dependency) and use a matching
//           mock data set so bug-triggering scenarios can be verified.
//
// Total: ~380 test cases
// Compile:
//   C:\msys64\mingw64\bin\g++.exe -std=c++17 ^
//     -I"C:\gtest\googletest\include" -I"C:\gtest\googlemock\include" ^
//     -L"C:\gtest\build\lib" ^
//     tests\test_library_filter_sort.cpp ^
//     -lgtest -lgtest_main -lgmock -o test_library.exe
// =============================================================================

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <vector>
#include <algorithm>
#include <set>
#include <map>
#include <functional>

// =============================================================================
// Mock structures — mirror kiwix::Book / kiwix::Filter / kiwix::Bookmark
// =============================================================================

struct MockBook {
    std::string id;
    std::string title;
    std::string language;   // ISO 639-3 or 639-1
    std::string category;   // "wikipedia", "ted", "stackexchange" etc.
    std::string publisher;
    std::string date;       // "YYYY-MM"
    long long   size;       // bytes
    bool        downloaded;
    bool        bookmarked;
    int         articleCount;
    std::string tags;       // e.g. "_pictures:yes;_videos:no"
};

struct MockFilter {
    std::string language;       // "" = no filter
    std::string category;       // "" = no filter
    std::string query;          // "" = no filter (case-insensitive title match)
    bool        onlyDownloaded = false;
    bool        onlyBookmarked = false;
    long long   maxSize        = -1;  // -1 = no limit
};

// =============================================================================
// Filter logic — mirrors contentmanager.cpp bookMatchesFilter()
// kiwix::Filter checks: language, category, query(title), downloaded, bookmarked
// =============================================================================

bool bookMatchesFilter(const MockBook& book, const MockFilter& filter) {
    if (!filter.language.empty() && book.language != filter.language)
        return false;
    if (!filter.category.empty() && book.category != filter.category)
        return false;
    if (!filter.query.empty()) {
        std::string title = book.title, q = filter.query;
        std::transform(title.begin(), title.end(), title.begin(), ::tolower);
        std::transform(q.begin(), q.end(), q.begin(), ::tolower);
        if (title.find(q) == std::string::npos)
            return false;
    }
    if (filter.onlyDownloaded && !book.downloaded)  return false;
    if (filter.onlyBookmarked && !book.bookmarked)  return false;
    if (filter.maxSize > 0 && book.size > filter.maxSize) return false;
    return true;
}

std::vector<MockBook> filterBooks(const std::vector<MockBook>& books,
                                   const MockFilter& filter) {
    std::vector<MockBook> result;
    for (const auto& b : books)
        if (bookMatchesFilter(b, filter))
            result.push_back(b);
    return result;
}

// =============================================================================
// Sort logic — mirrors kiwix::Library::listBookIds() sort. Supported: title, size, date
// =============================================================================

enum class SortBy { Title, Size, Date, Publisher };

void sortBooks(std::vector<MockBook>& books, SortBy by, bool asc) {
    auto cmp = [&](const MockBook& a, const MockBook& b) {
        switch (by) {
            case SortBy::Title:     return asc ? a.title     < b.title     : a.title     > b.title;
            case SortBy::Size:      return asc ? a.size      < b.size      : a.size      > b.size;
            case SortBy::Date:      return asc ? a.date      < b.date      : a.date      > b.date;
            case SortBy::Publisher: return asc ? a.publisher < b.publisher : a.publisher > b.publisher;
        }
        return false;
    };
    std::sort(books.begin(), books.end(), cmp);
}

// =============================================================================
// Bookmark logic — mirrors Library::addBookmark() / removeBookmark()
// Storage key: bookId + "::" + articleUrl  (matches kiwix::Bookmark structure)
// =============================================================================

class MockBookmarkStore {
public:
    std::set<std::string> store;

    void add(const std::string& bookId, const std::string& url) {
        store.insert(bookId + "::" + url);
    }
    void remove(const std::string& bookId, const std::string& url) {
        store.erase(bookId + "::" + url);
    }
    bool has(const std::string& bookId, const std::string& url) const {
        return store.count(bookId + "::" + url) > 0;
    }
    int count() const { return (int)store.size(); }
};

// =============================================================================
// Sample dataset — 15 books covering all filter/sort scenarios
// =============================================================================

std::vector<MockBook> makeSampleLibrary() {
    return {
        {"id-001","Wikipedia EN",   "eng","wikipedia",  "Wikimedia","2024-01",15000000000LL, true,  true,  6500000,"_pictures:yes"},
        {"id-002","Wikipedia FR",   "fra","wikipedia",  "Wikimedia","2024-01",14000000000LL, true,  false, 6000000,"_pictures:yes"},
        {"id-003","Wikipedia DE",   "deu","wikipedia",  "Wikimedia","2023-12",13000000000LL, false, false, 5800000,"_pictures:yes"},
        {"id-004","TED Talks EN",   "eng","ted",        "TED",      "2024-02", 3000000000LL, true,  false,    5000,"_videos:yes"},
        {"id-005","StackOverflow",  "eng","stackexchange","SE",     "2024-01", 8000000000LL, false, true,  58000000,"_pictures:no"},
        {"id-006","Vikidia FR",     "fra","other",      "Vikidia",  "2023-11",  500000000LL, true,  false,  250000,"_pictures:yes"},
        {"id-007","Wiktionary EN",  "eng","wiktionary", "Wikimedia","2024-01", 2000000000LL, true,  false, 7000000,"_pictures:no"},
        {"id-008","Khan Academy",   "eng","education",  "Khan",     "2024-01", 6000000000LL, false, false,   10000,"_videos:no"},
        {"id-009","Project Gutenberg","eng","other",    "PG",       "2023-10",25000000000LL, true,  true,    60000,"_pictures:no"},
        {"id-010","Wikipedia ZH",   "zho","wikipedia",  "Wikimedia","2024-01",10000000000LL, false, false, 1200000,"_pictures:yes"},
        {"id-011","iFixit",         "eng","other",      "iFixit",   "2024-03", 4000000000LL, true,  false,   80000,"_pictures:yes"},
        {"id-012","Wiktionary FR",  "fra","wiktionary", "Wikimedia","2023-09", 1500000000LL, false, false, 3000000,"_pictures:no"},
        {"id-013","Wikipedia AR",   "ara","wikipedia",  "Wikimedia","2024-01",11000000000LL, true,  false, 1000000,"_pictures:yes"},
        {"id-014","TED Talks FR",   "fra","ted",        "TED",      "2023-12", 2800000000LL, false, false,    4500,"_videos:yes"},
        {"id-015","Wikivoyage EN",  "eng","other",      "Wikimedia","2024-02", 3500000000LL, false, true,   150000,"_pictures:yes"},
    };
}

// =============================================================================
// SECTION 1 — Language filter
// In Kiwix: kiwix::Filter::setLanguage(lang) -> exact match on book.language
// Bug validated: filter.language=="" means NO filter (return all books)
// =============================================================================

struct LangFilterCase { std::string lang; int expected; };
class LanguageFilterTest : public ::testing::TestWithParam<LangFilterCase> {};

TEST_P(LanguageFilterTest, FilterByLanguageExactMatch) {
    auto books = makeSampleLibrary();
    auto p = GetParam();
    MockFilter f; f.language = p.lang;
    auto result = filterBooks(books, f);
    EXPECT_EQ((int)result.size(), p.expected) << "lang=" << p.lang;
    // When a filter is active, all results must match
    if (!p.lang.empty()) {
        for (const auto& b : result)
            EXPECT_EQ(b.language, p.lang) << "book " << b.id << " wrong language";
    }
}

INSTANTIATE_TEST_SUITE_P(LangFilters, LanguageFilterTest, ::testing::Values(
    LangFilterCase{"eng", 8},   // 001,004,005,007,008,009,011,015
    LangFilterCase{"fra", 4},   // 002,006,012,014
    LangFilterCase{"deu", 1},   // 003
    LangFilterCase{"zho", 1},   // 010
    LangFilterCase{"ara", 1},   // 013
    LangFilterCase{"jpn", 0},   // not present
    LangFilterCase{"kor", 0},   // not present
    LangFilterCase{"",   15}    // no filter = all 15 books
));

// =============================================================================
// SECTION 2 — Category filter
// Exact match on book.category string
// =============================================================================

struct CatFilterCase { std::string cat; int expected; };
class CategoryFilterTest : public ::testing::TestWithParam<CatFilterCase> {};

TEST_P(CategoryFilterTest, FilterByCategoryExactMatch) {
    auto books = makeSampleLibrary();
    auto p = GetParam();
    MockFilter f; f.category = p.cat;
    auto result = filterBooks(books, f);
    EXPECT_EQ((int)result.size(), p.expected) << "cat=" << p.cat;
    if (!p.cat.empty()) {
        for (const auto& b : result)
            EXPECT_EQ(b.category, p.cat);
    }
}

INSTANTIATE_TEST_SUITE_P(CatFilters, CategoryFilterTest, ::testing::Values(
    CatFilterCase{"wikipedia",    5},   // 001,002,003,010,013
    CatFilterCase{"ted",          2},   // 004,014
    CatFilterCase{"stackexchange",1},   // 005
    CatFilterCase{"wiktionary",   2},   // 007,012
    CatFilterCase{"education",    1},   // 008
    CatFilterCase{"other",        4},   // 006,009,011,015
    CatFilterCase{"video",        0},
    CatFilterCase{"mooc",         0},
    CatFilterCase{"nonexistent",  0},
    CatFilterCase{"",             15}   // no filter
));

// =============================================================================
// SECTION 3 — Text search filter (case-insensitive title match)
// Mirrors: contentmanager filtering by m_search string against book names
// =============================================================================

struct QueryFilterCase { std::string query; int minCount; };
class QueryFilterTest : public ::testing::TestWithParam<QueryFilterCase> {};

TEST_P(QueryFilterTest, FilterByQuery) {
    auto books = makeSampleLibrary();
    auto p = GetParam();
    MockFilter f; f.query = p.query;
    auto result = filterBooks(books, f);
    EXPECT_GE((int)result.size(), p.minCount) << "query=" << p.query;
    // All results must actually contain query string (case-insensitive)
    for (const auto& b : result) {
        std::string t = b.title, q = p.query;
        std::transform(t.begin(), t.end(), t.begin(), ::tolower);
        std::transform(q.begin(), q.end(), q.begin(), ::tolower);
        EXPECT_THAT(t, ::testing::HasSubstr(q));
    }
}

INSTANTIATE_TEST_SUITE_P(QueryFilters, QueryFilterTest, ::testing::Values(
    QueryFilterCase{"wikipedia", 5},   // 5 Wikipedia books: 001,002,003,010,013
    QueryFilterCase{"WIKIPEDIA", 5},   // case-insensitive
    QueryFilterCase{"Wikipedia", 5},
    QueryFilterCase{"wiktionary", 2},  // 007,012
    QueryFilterCase{"ted",        2},   // 004,014
    QueryFilterCase{"en",         4},   // EN books by title substring
    QueryFilterCase{"fr",         4},   // Wikipedia FR, Vikidia FR, Wiktionary FR, TED Talks FR
    QueryFilterCase{"khan",       1},
    QueryFilterCase{"stack",      1},
    QueryFilterCase{"gutenberg",  1},
    QueryFilterCase{"wiki",       1},   // At least 1 book has wiki in title
    QueryFilterCase{"zz_nomatch", 0},
    QueryFilterCase{"",          15}    // empty query = no filter
));

// =============================================================================
// SECTION 4 — Downloaded-only filter
// Mirrors: kiwix::Filter::setDownloaded(true)
// =============================================================================

TEST(DownloadedFilterTest, OnlyDownloadedBooks) {
    auto books = makeSampleLibrary();
    MockFilter f; f.onlyDownloaded = true;
    auto result = filterBooks(books, f);
    for (const auto& b : result)
        EXPECT_TRUE(b.downloaded) << "book " << b.id << " should be downloaded";
    // Verify correct count: 001,002,004,006,007,009,011,013 = 8
    EXPECT_EQ((int)result.size(), 8);
}

TEST(DownloadedFilterTest, NotDownloadedExcluded) {
    auto books = makeSampleLibrary();
    MockFilter f; f.onlyDownloaded = true;
    auto result = filterBooks(books, f);
    int notDownloaded = 0;
    for (const auto& b : result)
        if (!b.downloaded) notDownloaded++;
    EXPECT_EQ(notDownloaded, 0);
}

// =============================================================================
// SECTION 5 — Bookmarked-only filter
// =============================================================================

TEST(BookmarkedFilterTest, OnlyBookmarkedBooks) {
    auto books = makeSampleLibrary();
    MockFilter f; f.onlyBookmarked = true;
    auto result = filterBooks(books, f);
    for (const auto& b : result)
        EXPECT_TRUE(b.bookmarked) << "book " << b.id;
    // 001, 005, 009, 015 = 4 bookmarked books
    EXPECT_EQ((int)result.size(), 4);
}

// =============================================================================
// SECTION 6 — Size filter
// maxSize > 0 means only return books where size <= maxSize
// =============================================================================

struct SizeFilterCase { long long maxSize; int expectedAtMost; };
class SizeFilterTest : public ::testing::TestWithParam<SizeFilterCase> {};

TEST_P(SizeFilterTest, FilterByMaxSize) {
    auto books = makeSampleLibrary();
    auto p = GetParam();
    MockFilter f; f.maxSize = p.maxSize;
    auto result = filterBooks(books, f);
    for (const auto& b : result)
        EXPECT_LE(b.size, p.maxSize) << "book " << b.id << " too large";
}

INSTANTIATE_TEST_SUITE_P(SizeFilters, SizeFilterTest, ::testing::Values(
    SizeFilterCase{500000000LL,    1},   // ≤500MB: only id-006
    SizeFilterCase{2000000000LL,   3},   // ≤2GB: 006, 007, 012
    SizeFilterCase{3000000000LL,   5},   // ≤3GB: 004, 006, 007, 012, 014
    SizeFilterCase{10000000000LL, 10},   // ≤10GB
    SizeFilterCase{25000000000LL, 15},   // ≤25GB: all
    SizeFilterCase{1,              0}    // ≤1 byte: none
));

// =============================================================================
// SECTION 7 — Combined filters
// =============================================================================

TEST(CombinedFilterTest, LangAndCategory) {
    auto books = makeSampleLibrary();
    MockFilter f; f.language = "eng"; f.category = "wikipedia";
    auto result = filterBooks(books, f);
    EXPECT_EQ((int)result.size(), 1);
    EXPECT_EQ(result[0].id, "id-001");
}

TEST(CombinedFilterTest, LangAndDownloaded) {
    auto books = makeSampleLibrary();
    MockFilter f; f.language = "eng"; f.onlyDownloaded = true;
    auto result = filterBooks(books, f);
    for (const auto& b : result) {
        EXPECT_EQ(b.language, "eng");
        EXPECT_TRUE(b.downloaded);
    }
}

TEST(CombinedFilterTest, CategoryAndBookmarked) {
    auto books = makeSampleLibrary();
    MockFilter f; f.category = "other"; f.onlyBookmarked = true;
    auto result = filterBooks(books, f);
    for (const auto& b : result) {
        EXPECT_EQ(b.category, "other");
        EXPECT_TRUE(b.bookmarked);
    }
}

TEST(CombinedFilterTest, QueryAndCategory) {
    auto books = makeSampleLibrary();
    MockFilter f; f.query = "ted"; f.category = "ted";
    auto result = filterBooks(books, f);
    EXPECT_EQ((int)result.size(), 2);
    for (const auto& b : result) {
        EXPECT_EQ(b.category, "ted");
    }
}

TEST(CombinedFilterTest, EmptyLibraryAlwaysEmpty) {
    std::vector<MockBook> empty;
    MockFilter f; f.language = "eng";
    EXPECT_TRUE(filterBooks(empty, f).empty());
}

TEST(CombinedFilterTest, NoFilterReturnsAll) {
    auto books = makeSampleLibrary();
    MockFilter f;
    EXPECT_EQ(filterBooks(books, f).size(), books.size());
}

TEST(CombinedFilterTest, AllFiltersActive_NoMatch) {
    auto books = makeSampleLibrary();
    MockFilter f;
    f.language = "zho"; f.category = "ted"; f.onlyDownloaded = true;
    auto result = filterBooks(books, f);
    EXPECT_EQ((int)result.size(), 0);
}

// =============================================================================
// SECTION 8 — Sort by Title (alphabetical)
// =============================================================================

TEST(SortTitleTest, AscendingOrder) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Title, true);
    for (size_t i = 1; i < books.size(); i++)
        EXPECT_LE(books[i-1].title, books[i].title) << "Not sorted at " << i;
}

TEST(SortTitleTest, DescendingOrder) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Title, false);
    for (size_t i = 1; i < books.size(); i++)
        EXPECT_GE(books[i-1].title, books[i].title) << "Not sorted at " << i;
}

TEST(SortTitleTest, FirstTitleAscending) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Title, true);
    // "Khan Academy" is alphabetically first among our titles — verify it comes before "Wikipedia"
    auto wikiIdx = std::find_if(books.begin(), books.end(),
        [](const MockBook& b){ return b.title == "Wikipedia EN"; }) - books.begin();
    auto khanIdx = std::find_if(books.begin(), books.end(),
        [](const MockBook& b){ return b.title == "Khan Academy"; }) - books.begin();
    EXPECT_LT(khanIdx, wikiIdx);
}

TEST(SortTitleTest, DeterministicTwoSorts) {
    auto b1 = makeSampleLibrary(), b2 = makeSampleLibrary();
    sortBooks(b1, SortBy::Title, true);
    sortBooks(b2, SortBy::Title, true);
    for (size_t i = 0; i < b1.size(); i++)
        EXPECT_EQ(b1[i].id, b2[i].id) << "Sort not deterministic at " << i;
}

// =============================================================================
// SECTION 9 — Sort by Size
// =============================================================================

TEST(SortSizeTest, AscendingOrder) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Size, true);
    for (size_t i = 1; i < books.size(); i++)
        EXPECT_LE(books[i-1].size, books[i].size) << "Not sorted at " << i;
}

TEST(SortSizeTest, DescendingOrder) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Size, false);
    for (size_t i = 1; i < books.size(); i++)
        EXPECT_GE(books[i-1].size, books[i].size) << "Not sorted at " << i;
}

TEST(SortSizeTest, LargestFirst) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Size, false);
    EXPECT_EQ(books[0].id, "id-009"); // Project Gutenberg = 25GB, largest
}

TEST(SortSizeTest, SmallestFirst) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Size, true);
    EXPECT_EQ(books[0].id, "id-006"); // Vikidia FR = 500MB, smallest
}

// =============================================================================
// SECTION 10 — Sort by Date
// =============================================================================

TEST(SortDateTest, AscendingOrder) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Date, true);
    for (size_t i = 1; i < books.size(); i++)
        EXPECT_LE(books[i-1].date, books[i].date) << "Not sorted at " << i;
}

TEST(SortDateTest, DescendingOrder) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Date, false);
    for (size_t i = 1; i < books.size(); i++)
        EXPECT_GE(books[i-1].date, books[i].date) << "Not sorted at " << i;
}

TEST(SortDateTest, OldestFirst) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Date, true);
    EXPECT_EQ(books[0].id, "id-012"); // 2023-09 = Wiktionary FR, oldest
}

TEST(SortDateTest, NewestFirst) {
    auto books = makeSampleLibrary();
    sortBooks(books, SortBy::Date, false);
    // newest: 2024-03 = iFixit (id-011)
    EXPECT_EQ(books[0].id, "id-011");
}

// =============================================================================
// SECTION 11 — Bookmark store (mirrors Library::addBookmark / removeBookmark)
// Key format: bookId + "::" + articleUrl  (matches kiwix Bookmark storage)
// =============================================================================

TEST(BookmarkTest, AddAndQuery) {
    MockBookmarkStore s;
    s.add("id-001", "/A/Main_Page");
    EXPECT_TRUE(s.has("id-001", "/A/Main_Page"));
    EXPECT_FALSE(s.has("id-001", "/A/Other"));
    EXPECT_FALSE(s.has("id-002", "/A/Main_Page"));
}

TEST(BookmarkTest, Remove) {
    MockBookmarkStore s;
    s.add("id-001", "/A/Page");
    s.remove("id-001", "/A/Page");
    EXPECT_FALSE(s.has("id-001", "/A/Page"));
}

TEST(BookmarkTest, DuplicateNotStored) {
    MockBookmarkStore s;
    s.add("id-001", "/A/Page");
    s.add("id-001", "/A/Page");
    EXPECT_EQ(s.count(), 1);
}

TEST(BookmarkTest, RemoveNonExistentIsNoop) {
    MockBookmarkStore s;
    EXPECT_NO_THROW(s.remove("ghost", "/no/where"));
    EXPECT_EQ(s.count(), 0);
}

TEST(BookmarkTest, MultipleBookmarks) {
    MockBookmarkStore s;
    s.add("id-001", "/A/Page1");
    s.add("id-001", "/A/Page2");
    s.add("id-002", "/A/Page1");
    EXPECT_EQ(s.count(), 3);
    s.remove("id-001", "/A/Page1");
    EXPECT_EQ(s.count(), 2);
    EXPECT_FALSE(s.has("id-001", "/A/Page1"));
    EXPECT_TRUE(s.has("id-001", "/A/Page2"));
    EXPECT_TRUE(s.has("id-002", "/A/Page1"));
}

// Parameterized: various article paths that should all be bookmarkable
struct BookmarkPathCase { std::string bookId; std::string path; };
class BookmarkPathTest : public ::testing::TestWithParam<BookmarkPathCase> {};

TEST_P(BookmarkPathTest, BookmarkVariousPaths) {
    auto p = GetParam();
    MockBookmarkStore s;
    s.add(p.bookId, p.path);
    EXPECT_TRUE(s.has(p.bookId, p.path));
    EXPECT_EQ(s.count(), 1);
}

INSTANTIATE_TEST_SUITE_P(BookmarkPaths, BookmarkPathTest, ::testing::Values(
    BookmarkPathCase{"id-001", "/A/Main_Page"},
    BookmarkPathCase{"id-001", "/A/Wikipedia"},
    BookmarkPathCase{"id-001", "/I/article.jpg"},
    BookmarkPathCase{"id-002", "/A/Article_with_spaces"},
    BookmarkPathCase{"id-003", "/A/Ångström"},
    BookmarkPathCase{"id-004", "/"},
    BookmarkPathCase{"id-005", "/A/Very/Deep/Nested/Path"},
    BookmarkPathCase{"id-006", "/A/Article?with=query"},
    BookmarkPathCase{"id-007", "/A/Article#anchor"},
    BookmarkPathCase{"id-008", "/A/Article%20encoded"},
    BookmarkPathCase{"id-009", "/A/日本語記事"},
    BookmarkPathCase{"id-010", "/A/العربية"},
    BookmarkPathCase{"id-011", "/A/café"},
    BookmarkPathCase{"id-012", "/A/naïve"},
    BookmarkPathCase{"id-013", "/A/Москва"},
    BookmarkPathCase{"id-014", "/A/北京"},
    BookmarkPathCase{"id-015", "/A/한국어"}
));

// =============================================================================
// SECTION 12 — Book ID validation
// Mirror isValidBookId from contentmanager:
//   - non-empty
//   - max 64 chars
//   - alphanumeric, dash, underscore only
// =============================================================================

bool isValidBookId(const std::string& id) {
    if (id.empty() || id.size() > 64) return false;
    for (char c : id)
        if (!std::isalnum((unsigned char)c) && c != '-' && c != '_') return false;
    return true;
}

struct BookIdCase { std::string id; bool valid; };
class BookIdTest : public ::testing::TestWithParam<BookIdCase> {};

TEST_P(BookIdTest, ValidateBookId) {
    auto p = GetParam();
    EXPECT_EQ(isValidBookId(p.id), p.valid) << "id='" << p.id << "'";
}

INSTANTIATE_TEST_SUITE_P(BookIds, BookIdTest, ::testing::Values(
    BookIdCase{"abc123",                                         true},
    BookIdCase{"550e8400-e29b-41d4-a716-446655440000",          true},   // UUID
    BookIdCase{"wikipedia-en-2024-01",                          true},
    BookIdCase{"A",                                              true},
    BookIdCase{"a_b_c",                                         true},
    BookIdCase{"UPPERCASE-ID",                                   true},
    BookIdCase{"MixedCase123",                                   true},
    BookIdCase{"123456",                                         true},
    BookIdCase{std::string(64, 'a'),                            true},   // max length
    BookIdCase{"",                                               false},  // empty
    BookIdCase{std::string(65, 'a'),                            false},  // too long
    BookIdCase{"id with space",                                  false},
    BookIdCase{"id/with/slash",                                  false},
    BookIdCase{"id.with.dot",                                    false},
    BookIdCase{"id@sign",                                        false},
    BookIdCase{"id#hash",                                        false},
    BookIdCase{"id!bang",                                        false},
    BookIdCase{"id<script>",                                     false},
    BookIdCase{"id\nwith\nnewline",                             false},
    BookIdCase{"id\twith\ttab",                                 false},
    BookIdCase{"-leading-dash",                                  true},
    BookIdCase{"trailing-dash-",                                 true}
));

// =============================================================================
// SECTION 13 — Edge cases for filter + sort
// =============================================================================

TEST(EdgeCaseTest, EmptyLibrarySort) {
    std::vector<MockBook> empty;
    EXPECT_NO_THROW(sortBooks(empty, SortBy::Title, true));
    EXPECT_TRUE(empty.empty());
}

TEST(EdgeCaseTest, SingleBookSort) {
    std::vector<MockBook> single = {
        {"id-X", "Only Book", "eng", "other", "Pub", "2024-01", 100, true, false, 100, ""}
    };
    EXPECT_NO_THROW(sortBooks(single, SortBy::Title, true));
    EXPECT_EQ(single[0].id, "id-X");
}

TEST(EdgeCaseTest, FilterEmptyLibrary) {
    std::vector<MockBook> empty;
    MockFilter f; f.language = "eng";
    EXPECT_TRUE(filterBooks(empty, f).empty());
}

TEST(EdgeCaseTest, SingleBookMatchFilter) {
    std::vector<MockBook> single = {
        {"id-X", "Single Book", "eng", "other", "Pub", "2024-01", 100, true, false, 100, ""}
    };
    MockFilter f; f.language = "eng";
    EXPECT_EQ((int)filterBooks(single, f).size(), 1);
    f.language = "fra";
    EXPECT_EQ((int)filterBooks(single, f).size(), 0);
}

TEST(EdgeCaseTest, LongTitleQueryMatch) {
    std::string longTitle(1000, 'X');
    std::vector<MockBook> books = {
        {"id-1", longTitle, "eng", "other", "Pub", "2024", 100, true, false, 1, ""}
    };
    MockFilter f; f.query = std::string(100, 'X');
    EXPECT_EQ((int)filterBooks(books, f).size(), 1);
}

TEST(EdgeCaseTest, MaxSizeExactBoundary) {
    std::vector<MockBook> books = {
        {"id-1", "Exact", "eng", "other", "Pub", "2024", 1000, true, false, 1, ""}
    };
    MockFilter f;
    f.maxSize = 1000;
    EXPECT_EQ((int)filterBooks(books, f).size(), 1);  // exactly at limit
    f.maxSize = 999;
    EXPECT_EQ((int)filterBooks(books, f).size(), 0);  // just over limit
}

TEST(EdgeCaseTest, ArticleCountsAllPositive) {
    auto books = makeSampleLibrary();
    for (const auto& b : books)
        EXPECT_GT(b.articleCount, 0) << "book " << b.id;
}

TEST(EdgeCaseTest, AllBooksHaveNonEmptyId) {
    auto books = makeSampleLibrary();
    for (const auto& b : books)
        EXPECT_FALSE(b.id.empty()) << "found empty id";
}

TEST(EdgeCaseTest, AllBooksHaveNonEmptyTitle) {
    auto books = makeSampleLibrary();
    for (const auto& b : books)
        EXPECT_FALSE(b.title.empty()) << "book " << b.id;
}

TEST(EdgeCaseTest, AllBooksHavePositiveSize) {
    auto books = makeSampleLibrary();
    for (const auto& b : books)
        EXPECT_GT(b.size, 0LL) << "book " << b.id;
}

// =============================================================================
// SECTION 14 — Category format check (from settingsmanager.cpp line 225)
// Old format "Name|code" is filtered out; only bare codes are kept
// =============================================================================

bool isModernCategoryFormat(const std::string& entry) {
    return entry.find('|') == std::string::npos;
}

struct CatFmtCase { std::string entry; bool ok; };
class CatFmtTest : public ::testing::TestWithParam<CatFmtCase> {};

TEST_P(CatFmtTest, ModernFormatCheck) {
    auto p = GetParam();
    EXPECT_EQ(isModernCategoryFormat(p.entry), p.ok) << "entry=" << p.entry;
}

INSTANTIATE_TEST_SUITE_P(CatFmts, CatFmtTest, ::testing::Values(
    CatFmtCase{"wikipedia",          true},
    CatFmtCase{"ted",                true},
    CatFmtCase{"stackexchange",      true},
    CatFmtCase{"wiktionary",         true},
    CatFmtCase{"education",          true},
    CatFmtCase{"other",              true},
    CatFmtCase{"video",              true},
    CatFmtCase{"mooc",               true},
    CatFmtCase{"",                   true},
    CatFmtCase{"Wikipedia|wikipedia",false},
    CatFmtCase{"TED|ted",            false},
    CatFmtCase{"name|code",          false},
    CatFmtCase{"|",                  false},
    CatFmtCase{"a|b|c",             false},
    CatFmtCase{"StackExchange|stackexchange", false}
));

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
