/**
 * FILE: test_fuzzing_demo.cpp
 * MỤC ĐÍCH:
 *   Minh họa thực tế phương pháp "Automated Data-Driven Test" chuyên dùng để trị 
 *   yêu cầu "Generate 1000+ Test Cases" của đồ án một cách tự động chỉ với 1 đoạn code.
 * 
 *   Lưu ý: Để đoạn code này compile được trực tiếp mà không cần cài đặt Qt phiền phức,
 *   tôi đã mô phỏng một hàm `KiwixParseSearchQuery` (tương đương với mã trong `searchbar.cpp`
 *   của Kiwix). Hàm này có dính 1 Bug ẩn: nếu chữ dài quá 50 ký tự sẽ gây Crash hệ thống.
 */

#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <stdexcept>

// =========================================================================
// 1. MÔ PHỎNG HÀM TRONG MÃ NGUỒN KIWIX (Sẽ được thay bằng src/searchbar.h)
// =========================================================================
bool KiwixParseSearchQuery(const std::string& query) {
    // BUG TIỀM ẨN CỦA DEV: Lỗi tràn bộ đệm khi chuỗi nhập vào quá dài
    if (query.length() > 50) {
        throw std::out_of_range("CRASH: Kich hoat loi Tran Bo Dem (Buffer Overflow)!!!");
    }
    // Logic tìm kiếm thông thường
    if (query.find("DROP TABLE") != std::string::npos) return false;
    return true;
}

// =========================================================================
// 2. KHỞI TẠO BỘ TẠO DỮ LIỆU TỰ ĐỘNG (Autogenerate 1,000 Test cases)
// =========================================================================
std::vector<std::string> Generate1000BadInputs() {
    std::vector<std::string> inputs;
    
    // Thêm các Edge Cases nguy hiểm có tính tùy chọn
    inputs.push_back(""); // Chuỗi rỗng
    inputs.push_back("../../../windows/system32"); // Lỗi xuyên thấu thư mục
    inputs.push_back("DROP TABLE users;--"); // Lõi chèn mã SQL
    inputs.push_back("Ký tự Emoji: 💥💀🚨"); // Lỗi UTF-8

    // Vòng lặp tự động nhồi 1000 Cases rác vào hệ thống
    for (int i = 0; i < 1000; i++) {
        inputs.push_back("NormalSearchString_Number_" + std::to_string(i));
    }

    // CỐ TÌNH CHÈN VÀO 1 CHUỖI VŨ KHÍ (Dài 60 ký tự chữ 'A')
    // Để chứng minh Fuzzer sẽ tìm ra được Bug ẩn của hàm phía trên.
    std::string explosiveString(60, 'A'); 
    inputs.push_back(explosiveString);

    return inputs;
}

// =========================================================================
// 3. GẮN DỮ LIỆU VÀO GOOGLE TEST (Parameterized Test)
// =========================================================================

// Cấu trúc class phải kế thừa từ `testing::TestWithParam<Kiểu_Dữ_Liệu>`
class SearchBarFuzzTest : public ::testing::TestWithParam<std::string> {
};

// Viết MỘT (01) test case duy nhất
TEST_P(SearchBarFuzzTest, DoesNotCrashUnderMaliciousInput) {
    // Rút Input dị dạng từ cục Data ra
    std::string bad_input = GetParam();
    
    // Gọi hàm thực tế của Kiwix
    // EXPECT_NO_THROW: Đảm bảo phần mềm Kiwix không văng Crash (Exception)
    EXPECT_NO_THROW({
        KiwixParseSearchQuery(bad_input);
    }) << "PHÁT HIỆN FAILURE: Kiwix đã bị văng Crash (Exception) khi xử lý đoạn chũ này: " << bad_input;
}

// Bơm danh sách 1000+ inputs truyền vào cái Test duy nhất ở trên
INSTANTIATE_TEST_SUITE_P(
    KiwixAutoFuzzing,
    SearchBarFuzzTest,
    ::testing::ValuesIn(Generate1000BadInputs())
);
