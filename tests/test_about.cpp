/**
 * FILE: test_about.cpp
 * PURPOSE: 
 *   Provides sample unit test cases to verify the functionality of the "About" dialog (about.cpp).
 *   Utilizes the Google Test (GTest) framework in conjunction with Qt5.
 * 
 * NOTE ON TESTING QT GUI COMPONENTS:
 *   - Qt widgets (such as QDialog, QPushButton, etc.) REQUIRE a running instance
 *     of `QApplication` to exist before they can be instantiated.
 *   - Therefore, we use a Test Fixture (a class inheriting from ::testing::Test) 
 *     to safely set up and tear down this application environment for each test.
 */

#include <gtest/gtest.h>
#include <QApplication>

// Include the header of the class being tested
#include "../src/about.h" 

// ==============================================================================
// 1. TEST FIXTURE (Environment Setup Area)
// ==============================================================================
/**
 * @class AboutTestFixture
 * @brief Prepares the system state before each test and cleans up afterward.
 */
class AboutTestFixture : public ::testing::Test {
protected:
    // Pointer to the simulated GUI application
    QApplication* app;

    // SetUp() is automatically called by GTest BEFORE each test case (TEST_F)
    void SetUp() override {
        // Simulate command-line arguments required by QApplication
        int argc = 1;
        static char arg0[] = "test_runner";
        static char* argv[] = { arg0, nullptr };
        
        // Initialize the Qt application environment (necessary for all Widgets/Dialogs)
        app = new QApplication(argc, argv);
    }

    // TearDown() is automatically called by GTest AFTER each test case (TEST_F)
    void TearDown() override {
        // Clean up memory, destroy the application environment
        delete app;
    }
};


// ==============================================================================
// 2. TEST CASE DEFINITIONS
// ==============================================================================

/**
 * TEST CASE ID: TC-ABOUT-001
 * CATEGORY    : Smoke Test / Instantiation
 * PURPOSE     : 
 *   Verifies that the AboutDialog can be instantiated without crashing the program.
 *   This proves that the `about.ui` XML file is valid and the static string 
 *   replacement logic in `about.cpp` executes successfully.
 */
TEST_F(AboutTestFixture, InstantiationDoesNotCrash) {
    // [Arrange]: The Qt environment is already prepared by the Fixture's SetUp()
    
    // [Act]: Instantiate the About object
    About* aboutDialog = new About(nullptr);

    // [Assert]: 
    // Verify that the object points to a valid memory address (is not Null)
    EXPECT_NE(aboutDialog, nullptr) << "Error: Failed to instantiate the About dialog. Object is Null!";
    
    // Clean up local memory
    delete aboutDialog;
}

/**
 * TEST CASE ID: TC-ABOUT-002
 * CATEGORY    : Boundary / Memory Management Test
 * PURPOSE     : 
 *   Verifies the correct parenting hierarchy of the UI component.
 *   When the About dialog is spawned by a larger window (Parent), 
 *   it must correctly register this relationship so that if the parent is destroyed, 
 *   the dialog is destroyed as well, preventing memory leaks.
 */
TEST_F(AboutTestFixture, WindowCorrectlyRegistersParent) {
    // [Arrange]: Initialize a dummy widget to act as the Parent Window
    QWidget parentWindow;

    // [Act]: Instantiate the About dialog and assign parentWindow as its parent
    About aboutDialog(&parentWindow);

    // [Assert]: Verify that the dialog's parent matches the dummy parentWindow
    EXPECT_EQ(aboutDialog.parent(), &parentWindow) << "Error: The About dialog did not correctly register its QWidget parent!";
}

// ==============================================================================
// DEVELOPER NOTES FOR C++ TESTING:
// ==============================================================================
// If you examine `src/about.cpp`, you will notice that the entire string translation process
// (toHtml()->replace()) directly modifies the `ui->aboutText` variable.
// The challenge here is that `ui` is declared under the `private` access modifier in `about.h`.
// External code (like GTest) CANNOT see or access this private variable to verify its content.
// 
// SOLUTION: If you want to perform deeper tests to verify that the displayed text actually 
// contains the word "{{VERSION}}", you must open `about.h` and explicitly declare a public Getter method:
// 
// public:
//     QString getDialogHtmlText() const { return ui->aboutText->toHtml(); }
// 
// Then, inside your test, you can call it after the [Act] phase:
//     EXPECT_TRUE(aboutDialog->getDialogHtmlText().contains("Kiwix Desktop"));
