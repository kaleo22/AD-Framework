@echo off
setlocal

call "%~dp0test_req_11_20.bat" --gtest_also_run_disabled_tests --gtest_filter=GameEngineTest.DISABLED_F_028_F_029_GraphicalStateAndPixelArt --gtest_output="xml:%~dp0..\build\tests\req_28_29_results.xml" %*
exit /b %errorlevel%
