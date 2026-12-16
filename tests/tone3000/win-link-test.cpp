// Tests, on Windows, that a plugin copied by hand from the .zip (no installer) sets up Bass Prism Pro Link by itself.
// The workflow puts this test program where the plugin file would be (bass-prism-pro.vst3\Contents\x86_64-win)
// and the helper in bass-prism-pro.vst3\Contents\Resources, exactly like the .zip download, then runs it.
#ifndef UNICODE
#define UNICODE
#endif
#include "../../plugins/bass-prism-pro/T3KLink.hpp"
#include "../../plugins/bass-prism-pro/T3KCore.hpp"
#include <windows.h>
#include <shellapi.h>
#include <cstdio>
#include <string>

static int fails = 0;
static void check(const char* what, bool ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++fails; fflush(stdout); }

static const wchar_t* const kKey = L"Software\\Classes\\bassprismpro";

static std::wstring command()
{
    wchar_t buf[2048];
    DWORD size = sizeof(buf);
    if (RegGetValueW(HKEY_CLASSES_ROOT, L"bassprismpro\\shell\\open\\command", nullptr, RRF_RT_REG_SZ, nullptr, buf, &size) != ERROR_SUCCESS)
        return std::wstring();
    return buf;
}

static void setCommand(const std::wstring& cmd)
{
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, (std::wstring(kKey) + L"\\shell\\open\\command").c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) != ERROR_SUCCESS) return;
    RegSetValueExW(k, nullptr, 0, REG_SZ, (const BYTE*)cmd.c_str(), (DWORD)((cmd.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(k);
}

// opens a bassprismpro:// address the way the web browser does, and waits for the helper's file in the inbox
static bool roundTrip(const char* state)
{
    const std::string url = std::string("bassprismpro://callback?code=ci&state=") + state + "&tone_id=1";
    const std::string drop = T3K::dataDir() + "\\inbox\\" + state + ".url";
    const std::wstring wurl(url.begin(), url.end());
    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"open";
    sei.lpFile = wurl.c_str();
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&sei)) { printf("     (ShellExecuteEx failed: %lu)\n", GetLastError()); return false; }
    if (sei.hProcess) { WaitForSingleObject(sei.hProcess, 10000); CloseHandle(sei.hProcess); }
    std::string got;
    for (int i = 0; i < 100 && !T3K::readFile(drop, got); ++i) Sleep(100);
    DeleteFileA(drop.c_str());
    printf("     the pedal got: %s\n", got.c_str());
    // Windows may tidy the address on the way (for example "callback/?..."): the pedal only reads the values in it
    return got.compare(0, 15, "bassprismpro://") == 0 && T3K::queryValue(got, "state") == state
        && T3K::queryValue(got, "code") == "ci" && T3K::queryValue(got, "tone_id") == "1";
}

int main()
{
    RegDeleteTreeW(HKEY_CURRENT_USER, kKey);
    check("before: bassprismpro:// opens nothing (no installer)", command().empty());

    check("the plugin sets up Bass Prism Pro Link by itself", T3K::linkReady());
    const std::wstring cmd = command();
    printf("     bassprismpro:// opens: %ls\n", cmd.c_str());
    check("...with the helper inside the VST3 folder", cmd.find(L"\\Contents\\Resources\\bass-prism-pro-link.exe\" \"%1\"") != std::wstring::npos);
    check("an address from the browser reaches the pedal", roundTrip("zip_check_1"));

    setCommand(L"\"C:\\Nowhere\\bass-prism-pro-link.exe\" \"%1\"");
    check("helper moved away: set up again", T3K::linkReady() && command() == cmd);
    check("...and it works again", roundTrip("zip_check_2"));

    check("asking again changes nothing", T3K::linkReady() && command() == cmd);

    RegDeleteTreeW(HKEY_CURRENT_USER, kKey);
    printf(fails ? "\n%d FAILED\n" : "\nALL OK\n", fails);
    return fails ? 1 : 0;
}
