@echo off

setlocal
cd /d "%~dp0.."
if not exist build mkdir build

set INC=/nologo /utf-8 /std:c++17 /O2 /EHsc /I"src" /I".pio\libdeps\esp32c3\QRCode\src"

echo [1/3] compiling shared objects
cl %INC% /c src\clock\date_time.cpp    /Fo:build\o_date_time.obj  || exit /b 1
cl %INC% /c src\clock\clock.cpp        /Fo:build\o_clock.obj      || exit /b 1
cl %INC% /c src\clock\clock_view.cpp   /Fo:build\o_clock_view.obj || exit /b 1
cl %INC% /c src\power\sleep_policy.cpp /Fo:build\o_power_sleep.obj || exit /b 1
cl %INC% /c src\entity\action.cpp      /Fo:build\o_action.obj     || exit /b 1
cl %INC% /c src\entity\fish.cpp        /Fo:build\o_entity_fish.obj || exit /b 1
cl %INC% /c src\entity\fish_rules.cpp  /Fo:build\o_rules.obj      || exit /b 1
cl %INC% /c src\entity\stage.cpp       /Fo:build\o_stage.obj      || exit /b 1
cl %INC% /c src\gfx\blit.cpp           /Fo:build\o_blit.obj       || exit /b 1
cl %INC% /c src\gfx\ease.cpp           /Fo:build\o_ease.obj       || exit /b 1
cl %INC% /c src\gfx\font.cpp           /Fo:build\o_font.obj       || exit /b 1
cl %INC% /c src\gfx\sprite.cpp         /Fo:build\o_sprite.obj     || exit /b 1
cl %INC% /c src\gfx\text.cpp           /Fo:build\o_text.obj       || exit /b 1
cl %INC% /c src\gfx\transform.cpp      /Fo:build\o_transform.obj  || exit /b 1
cl %INC% /c src\gfx\fonts\font16.cpp   /Fo:build\o_font16.obj     || exit /b 1
cl %INC% /c src\gfx\images\fish.cpp    /Fo:build\o_img_fish.obj   || exit /b 1
cl %INC% /c src\hal\random.cpp         /Fo:build\o_random.obj     || exit /b 1
cl %INC% /c src\hud\hud.cpp            /Fo:build\o_hud.obj        || exit /b 1
cl %INC% /c src\ui\ui.cpp              /Fo:build\o_ui.obj         || exit /b 1
cl %INC% /c tools\qrcode_host.cpp      /Fo:build\o_qrcode_host.obj || exit /b 1

set CORE=build\o_date_time.obj build\o_power_sleep.obj build\o_clock.obj build\o_clock_view.obj build\o_action.obj build\o_entity_fish.obj build\o_rules.obj build\o_stage.obj build\o_blit.obj build\o_ease.obj build\o_font.obj build\o_sprite.obj build\o_text.obj build\o_transform.obj build\o_font16.obj build\o_img_fish.obj build\o_random.obj build\o_hud.obj build\o_ui.obj build\o_qrcode_host.obj

echo [2/3] compiling check tools
cl %INC% /c tools\rule_check.cpp   /Fo:build\o_rule_check.obj   || exit /b 1
cl %INC% /c tools\text_check.cpp   /Fo:build\o_text_check.obj   || exit /b 1
cl %INC% /c tools\action_check.cpp /Fo:build\o_action_check.obj || exit /b 1
cl %INC% /c tools\ui_check.cpp     /Fo:build\o_ui_check.obj     || exit /b 1
cl %INC% /c tools\clock_check.cpp  /Fo:build\o_clock_check.obj  || exit /b 1
cl %INC% /c tools\clock_view_check.cpp /Fo:build\o_clock_view_check.obj || exit /b 1
cl %INC% /c tools\font_preview.cpp /Fo:build\o_font_preview.obj || exit /b 1
cl %INC% /c tools\viewport_check.cpp /Fo:build\o_viewport_check.obj || exit /b 1

echo [3/3] linking
link /nologo build\o_rule_check.obj   %CORE% /OUT:build\rule_check.exe   || exit /b 1
link /nologo build\o_text_check.obj   %CORE% /OUT:build\text_check.exe   || exit /b 1
link /nologo build\o_action_check.obj %CORE% /OUT:build\action_check.exe || exit /b 1
link /nologo build\o_ui_check.obj     %CORE% /OUT:build\ui_check.exe     || exit /b 1
link /nologo build\o_clock_check.obj  %CORE% /OUT:build\clock_check.exe  || exit /b 1
link /nologo build\o_clock_view_check.obj %CORE% /OUT:build\clock_view_check.exe || exit /b 1
link /nologo build\o_font_preview.obj %CORE% /OUT:build\font_preview.exe || exit /b 1
link /nologo build\o_viewport_check.obj %CORE% /OUT:build\viewport_check.exe || exit /b 1

echo.
echo done: build\rule_check.exe  build\text_check.exe  build\action_check.exe  build\ui_check.exe  build\clock_check.exe  build\clock_view_check.exe  build\font_preview.exe  build\viewport_check.exe
endlocal
