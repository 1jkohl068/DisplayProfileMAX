#include "release.h"
#include <winhttp.h>
#include <bcrypt.h>
#include <thread>
#include <memory>
#include <mutex>
namespace updater {
constexpr UINT done = WM_APP + 31;
struct Handle {
  HINTERNET h;
  ~Handle() {
    if (h)
      WinHttpCloseHandle(h);
  }
};
DWORD fetch(LPCWSTR server, const S &path, string &body, size_t limit) {
  Handle s{WinHttpOpen(L"DisplayProfileMAX/0.9.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                       nullptr, nullptr, 0)};
  if (!s.h)
    return 0;
  WinHttpSetTimeouts(s.h, 6000, 8000, 12000, 20000);
  Handle c{WinHttpConnect(s.h, server, INTERNET_DEFAULT_HTTPS_PORT, 0)};
  if (!c.h)
    return 0;
  Handle r{WinHttpOpenRequest(c.h, L"GET", path.c_str(), nullptr, nullptr,
                              nullptr, WINHTTP_FLAG_SECURE)};
  DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
  if (!r.h ||
      !WinHttpSetOption(r.h, WINHTTP_OPTION_REDIRECT_POLICY, &policy,
                        sizeof(policy)) ||
      !WinHttpSendRequest(r.h, nullptr, 0, nullptr, 0, 0, 0) ||
      !WinHttpReceiveResponse(r.h, nullptr))
    return 0;
  DWORD status = 0, n = sizeof(status);
  if (!WinHttpQueryHeaders(
          r.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr,
          &status, &n, nullptr) ||
      status != 200)
    return status;
  char buf[32768];
  DWORD got;
  while (WinHttpReadData(r.h, buf, sizeof(buf), &got)) {
    if (!got)
      return 200;
    if (body.size() + got > limit)
      return 0;
    body.append(buf, got);
  }
  return 0;
}
string checksum(string &data) {
  BCRYPT_ALG_HANDLE alg = nullptr;
  if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0))
    return {};
  BYTE hash[32];
  auto result = BCryptHash(alg, nullptr, 0, (PUCHAR)data.data(), data.size(),
                           hash, sizeof(hash));
  BCryptCloseAlgorithmProvider(alg, 0);
  if (result)
    return {};
  string hex;
  for (BYTE b : hash) {
    const char *digits = "0123456789abcdef";
    hex += digits[b >> 4];
    hex += digits[b & 15];
  }
  return hex;
}
S wide(const string &s) { return S(s.begin(), s.end()); }
struct Result {
  releases::Release release;
  S message, path;
};
bool running = false;
mutex resultLock;
unique_ptr<Result> completed;
unique_ptr<Result> take() {
  lock_guard<mutex> guard(resultLock);
  return move(completed);
}
void work(HWND w, releases::Release release) {
  auto result = make_unique<Result>();
  string data;
  if (release.tag.empty()) {
    DWORD status =
        fetch(L"api.github.com", L"/repos/1jkohl068/DisplayProfileMAX/releases/latest",
              data, 2000000);
    releases::Version latest{}, installed{};
    if (status == 404)
      result->message =
          L"No stable release was found on GitHub. Installed version Beta 0.9.0.";
    else if (status != 200 || !releases::metadata(data, release) ||
             !releases::parseVersion(release.tag, latest) ||
             !releases::parseVersion(releases::currentVersion, installed))
      result->message = L"Could not check GitHub releases. Check your "
                        L"connection or try again later.";
    else if (latest <= installed)
      result->message = L"DisplayProfile MAX Beta 0.9.0 is up to date.";
    else if (release.digest.empty())
      result->message = L"The new release has no verifiable "
                        L"DisplayProfileMAXSetup.exe. No update was installed.";
    else
      result->release = release;
  } else {
    S url = L"/1jkohl068/DisplayProfileMAX/releases/download/" + wide(release.tag) +
            L"/DisplayProfileMAXSetup.exe";
    if (fetch(L"github.com", url, data, 64 * 1024 * 1024) != 200 ||
        data.size() < 1024 || data.substr(0, 2) != "MZ" ||
        checksum(data) != release.digest)
      result->message = L"Download or SHA-256 verification failed. DisplayProfile MAX "
                        L"was left unchanged.";
    else {
      S path = dir + L"\\DisplayProfileMAXUpdate.exe";
      if (writeData(path, data.data(), data.size()))
        result->path = path;
      else
        result->message =
            L"Could not save the update. Close any open installer and retry.";
    }
  }
  {
    lock_guard<mutex> guard(resultLock);
    completed = move(result);
  }
  PostMessageW(w, done, 0, 0);
}
void start(releases::Release release = {}) {
  if (running)
    return;
  running = true;
  for (int i : {10, 13, 14, 16, 80, 82})
    EnableWindow(GetDlgItem(host, i), FALSE);
  SetDlgItemTextW(host, 71,
                  release.tag.empty() ? L"Checking..." : L"Downloading...");
  try {
    thread(work, host, release).detach();
  } catch (...) {
    running = false;
    for (int i : {10, 13, 14, 16, 80, 82})
      EnableWindow(GetDlgItem(host, i), TRUE);
    SetDlgItemTextW(host, 71, L"Update check finished.");
    info(L"Could not start the update check.", host);
  }
}
void finish() {
  running = false;
  for (int i : {10, 13, 14, 16, 80, 82})
    EnableWindow(GetDlgItem(host, i), TRUE);
  SetDlgItemTextW(host, 71, L"Update check finished.");
}
} // namespace updater
