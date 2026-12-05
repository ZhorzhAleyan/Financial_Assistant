cmake_minimum_required(VERSION 3.16)
project(Financial_Assistant LANGUAGES CXX)

# --- C++ standard --------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Qt automatic tooling ------------------------------------------------
# AUTOMOC runs moc on classes with Q_OBJECT (ChartView). AUTORCC/AUTOUIC are
# harmless to leave on for future resource/UI files.
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# --- Qt 6 modules --------------------------------------------------------
# Widgets: the GUI. Charts: line/bar/pie. Sql: the SQLite database access.
# Network: QPasswordDigestor (PBKDF2) for login password hashing.
find_package(Qt6 REQUIRED COMPONENTS Widgets Charts Sql Network)

add_library(ExpenseCore STATIC
        Expense.h
        ExpenseBuilder.h
        ExpenseRepository.h
        ExpenseRepository.cpp
        ExpenseValidation.h
        ExpenseValidation.cpp
        ExpenseSource.h
        ExpenseSource.cpp
        ExpenseCommand.h
        ExpenseCommand.cpp
        ExpenseController.h
        ExpenseController.cpp
)
target_include_directories(ExpenseCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ExpenseCore PUBLIC Qt6::Sql Qt6::Network)

add_executable(Financial_Assistant
        main.cpp
        Expense.h
        ExpenseBuilder.h
        AppConfig.h
        AppConfig.cpp
        ChartFactory.h
        ChartFactory.cpp
        ChartDataBuilder.h
        ChartDataBuilder.cpp
        ChartView.h
        ChartView.cpp
        AddExpenseDialog.h
        AddExpenseDialog.cpp
        LoginDialog.h
        LoginDialog.cpp
)

target_link_libraries(Financial_Assistant
        PRIVATE
        Qt6::Widgets
        Qt6::Charts
        ExpenseCore
)

include(CTest)
if(BUILD_TESTING)
    add_executable(ExpensePatternTests
            tests/ExpensePatternTests.cpp
            AddExpenseDialog.h
            AddExpenseDialog.cpp
    )
    target_link_libraries(ExpensePatternTests PRIVATE ExpenseCore Qt6::Widgets)
    add_test(NAME ExpensePatterns COMMAND ExpensePatternTests)
    set_tests_properties(ExpensePatterns PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
