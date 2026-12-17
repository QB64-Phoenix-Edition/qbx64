// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_network.hpp"
#include "diagnostics/qbx_error.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

#if defined(_WIN32)
#    include <winsock2.h>

#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#    include <winhttp.h>
#    include <ws2tcpip.h>
#else
#    include <arpa/inet.h>
#    include <curl/curl.h>
#    include <fcntl.h>
#    include <netdb.h>
#    include <netinet/in.h>
#    include <sys/socket.h>
#    include <sys/types.h>
#    include <unistd.h>
#endif

namespace QBX {

    namespace Network {

        namespace {

#if defined(_WIN32)
            using SocketType = SOCKET;
            constexpr SocketType InvalidSocket = INVALID_SOCKET;
#else
            using SocketType = int;
            constexpr SocketType InvalidSocket = -1;
#endif

            struct Connection {
                enum class Type { TcpClient, TcpHost, TcpAccepted, HttpClient, UdpClient, UdpHost } type;
                int64_t id = 0;
                bool connected = false;
                bool eof = false;
                int32_t statusCode = -1;

                explicit Connection(Type t) : type(t) {}

                virtual ~Connection() = default;
            };

            struct TcpConnection : Connection {
                SocketType socket = InvalidSocket;
                uint16_t port = 0;
                std::string host;
                std::vector<uint8_t> recvBuffer;

                TcpConnection() : Connection(Connection::Type::TcpClient) {}

                ~TcpConnection() override;

                void UpdateBuffer();
            };

            struct TcpHostConnection : Connection {
                SocketType socket = InvalidSocket;
                uint16_t port = 0;

                TcpHostConnection() : Connection(Connection::Type::TcpHost) {}

                ~TcpHostConnection() override;
            };

            struct UdpConnection : Connection {
                SocketType socket = InvalidSocket;
                uint16_t port = 0;
                std::string host;
                sockaddr_storage peerAddr{};
                socklen_t peerAddrLen = 0;
                bool hasPeer = false;
                std::vector<uint8_t> recvBuffer;

                explicit UdpConnection(bool isHost) : Connection(isHost ? Connection::Type::UdpHost : Connection::Type::UdpClient) {}

                ~UdpConnection() override;

                void UpdateBuffer();
            };

            struct HttpConnection : Connection {
                std::string url;
                std::string path;
                std::string body;
                std::size_t readPos = 0;
                int64_t contentLength = -1;

                HttpConnection() : Connection(Connection::Type::HttpClient) {}

                ~HttpConnection() override;
            };

            int64_t g_nextId = 1;
            std::unordered_map<int64_t, std::unique_ptr<Connection>> g_connections;
            std::mutex g_mutex;

#if defined(_WIN32)
            WSADATA g_wsaData{};
            bool g_wsaStarted = false;
#else
            bool g_curlInitialized = false;
#endif

            // Helper to encode a negative external handle from an internal id.
            [[nodiscard]] int64_t ExternalHandle(int64_t internalId) {
                return -(internalId + 1);
            }

            [[nodiscard]] int64_t InternalId(int64_t handle) {
                return -handle - 1;
            }

            [[nodiscard]] Connection *FindConnection(int64_t handle) {
                if (handle >= 0)
                    return nullptr;
                int64_t id = InternalId(handle);
                std::lock_guard<std::mutex> lock(g_mutex);
                auto it = g_connections.find(id);
                return (it != g_connections.end()) ? it->second.get() : nullptr;
            }

            [[nodiscard]] std::string ToUpperCopy(std::string_view s) {
                std::string out(s);
                std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
                return out;
            }

            [[nodiscard]] std::vector<std::string> Split(std::string_view s, char delim) {
                std::vector<std::string> parts;
                std::size_t start = 0;
                while (start < s.size()) {
                    std::size_t pos = s.find(delim, start);
                    if (pos == std::string_view::npos) {
                        parts.emplace_back(s.substr(start));
                        break;
                    }
                    parts.emplace_back(s.substr(start, pos - start));
                    start = pos + 1;
                }
                return parts;
            }

            [[nodiscard]] bool IsWouldBlock() {
#if defined(_WIN32)
                int err = WSAGetLastError();
                return err == WSAEWOULDBLOCK || err == WSAEINPROGRESS;
#else
                return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS;
#endif
            }

            void SetNonBlocking(SocketType s) {
#if defined(_WIN32)
                u_long mode = 1;
                ioctlsocket(s, FIONBIO, &mode);
#else
                int flags = fcntl(s, F_GETFL, 0);
                if (flags >= 0) {
                    fcntl(s, F_SETFL, flags | O_NONBLOCK);
                }
#endif
            }

            void CloseSocket(SocketType s) {
                if (s == InvalidSocket)
                    return;
#if defined(_WIN32)
                shutdown(s, SD_BOTH);
                closesocket(s);
#else
                shutdown(s, SHUT_RDWR);
                close(s);
#endif
            }

            [[nodiscard]] int ParsePort(std::string_view text) {
                if (text.empty())
                    return -1;
                int value = 0;
                for (char ch : text) {
                    if (ch < '0' || ch > '9')
                        return -1;
                    value = value * 10 + (ch - '0');
                    if (value > 65535)
                        return -1;
                }
                return value;
            }

            // Parse scheme, host, port and path from a URL such as
            // http://example.com:8080/some/path?query=1
            [[nodiscard]] bool ParseUrl(std::string_view url, std::string &scheme, std::string &host, int &port, std::string &path) {
                std::size_t schemeEnd = url.find("://");
                if (schemeEnd == std::string_view::npos)
                    return false;
                scheme = ToUpperCopy(url.substr(0, schemeEnd));
                if (scheme != "HTTP" && scheme != "HTTPS")
                    return false;

                std::string_view afterScheme = url.substr(schemeEnd + 3);
                std::size_t pathStart = afterScheme.find('/');
                std::string_view hostPort;
                if (pathStart == std::string_view::npos) {
                    hostPort = afterScheme;
                    path = "/";
                } else {
                    hostPort = afterScheme.substr(0, pathStart);
                    path = std::string(afterScheme.substr(pathStart));
                }

                std::string_view hostPart = hostPort;
                if (!hostPart.empty() && hostPart.front() == '[') {
                    std::size_t closeBracket = hostPart.find(']');
                    if (closeBracket == std::string_view::npos || closeBracket <= 1)
                        return false;
                    host = std::string(hostPart.substr(1, closeBracket - 1));
                    std::string_view afterBracket = hostPart.substr(closeBracket + 1);
                    if (!afterBracket.empty()) {
                        if (afterBracket.front() != ':')
                            return false;
                        port = ParsePort(afterBracket.substr(1));
                        if (port < 0)
                            return false;
                    } else {
                        port = (scheme == "HTTPS") ? 443 : 80;
                    }
                } else {
                    std::size_t colon = hostPart.rfind(':');
                    if (colon != std::string_view::npos) {
                        host = std::string(hostPart.substr(0, colon));
                        port = ParsePort(hostPart.substr(colon + 1));
                        if (port < 0)
                            return false;
                    } else {
                        host = std::string(hostPart);
                        port = (scheme == "HTTPS") ? 443 : 80;
                    }
                }
                if (host.empty())
                    return false;
                return true;
            }

            [[nodiscard]] std::string StripIpv6Brackets(std::string_view host) {
                if (host.size() >= 2 && host.front() == '[' && host.back() == ']') {
                    return std::string(host.substr(1, host.size() - 2));
                }
                return std::string(host);
            }

            [[nodiscard]] std::string FormatPeerIp(const sockaddr_storage &sa, socklen_t len) {
                if (sa.ss_family == AF_INET) {
                    const auto *sin = reinterpret_cast<const sockaddr_in *>(&sa);
                    char ip[INET_ADDRSTRLEN] = {};
                    if (inet_ntop(AF_INET, &sin->sin_addr, ip, sizeof(ip))) {
                        return std::string(ip);
                    }
                } else if (sa.ss_family == AF_INET6) {
                    const auto *sin6 = reinterpret_cast<const sockaddr_in6 *>(&sa);
                    if (IN6_IS_ADDR_V4MAPPED(&sin6->sin6_addr)) {
                        in_addr v4{};
                        std::memcpy(&v4, sin6->sin6_addr.s6_addr + 12, 4);
                        char ip[INET_ADDRSTRLEN] = {};
                        if (inet_ntop(AF_INET, &v4, ip, sizeof(ip))) {
                            return std::string(ip);
                        }
                    }
                    char host[NI_MAXHOST] = {};
                    if (getnameinfo(reinterpret_cast<const sockaddr *>(&sa), len, host, sizeof(host), nullptr, 0, NI_NUMERICHOST) == 0) {
                        return "[" + std::string(host) + "]";
                    }
                }
                return {};
            }

            [[nodiscard]] uint16_t ExtractPeerPort(const sockaddr_storage &sa) {
                if (sa.ss_family == AF_INET) {
                    return ntohs(reinterpret_cast<const sockaddr_in *>(&sa)->sin_port);
                }
                if (sa.ss_family == AF_INET6) {
                    return ntohs(reinterpret_cast<const sockaddr_in6 *>(&sa)->sin6_port);
                }
                return 0;
            }

            [[nodiscard]] bool BindDualStackSocket(int sockType, int protocol, int port, std::string_view bindHost, SocketType &outSock,
                                                   uint16_t &outBoundPort) {
                struct addrinfo hints{}, *res = nullptr;
                std::memset(&hints, 0, sizeof(hints));
                hints.ai_socktype = sockType;
                hints.ai_protocol = protocol;
                hints.ai_flags = AI_PASSIVE;

                const std::string portStr = std::to_string(port);
                const std::string cleanHost = StripIpv6Brackets(bindHost);
                const char *node = cleanHost.empty() ? nullptr : cleanHost.c_str();

                auto tryBind = [&](int family) -> bool {
                    hints.ai_family = family;
                    if (getaddrinfo(node, portStr.c_str(), &hints, &res) != 0) {
                        return false;
                    }
                    for (struct addrinfo *rp = res; rp != nullptr; rp = rp->ai_next) {
                        SocketType s = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
                        if (s == InvalidSocket) {
                            continue;
                        }
                        int opt = 1;
                        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&opt), sizeof(opt));
                        if (rp->ai_family == AF_INET6 && cleanHost.empty()) {
                            int v6only = 0;
                            setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char *>(&v6only), sizeof(v6only));
                        }
                        if (bind(s, rp->ai_addr, static_cast<int>(rp->ai_addrlen)) == 0) {
                            sockaddr_storage boundAddr{};
                            socklen_t boundLen = sizeof(boundAddr);
                            if (getsockname(s, reinterpret_cast<sockaddr *>(&boundAddr), &boundLen) == 0) {
                                outBoundPort = ExtractPeerPort(boundAddr);
                            } else {
                                outBoundPort = static_cast<uint16_t>(port);
                            }
                            outSock = s;
                            freeaddrinfo(res);
                            return true;
                        }
                        CloseSocket(s);
                    }
                    freeaddrinfo(res);
                    res = nullptr;
                    return false;
                };

                if (cleanHost.empty()) {
                    if (tryBind(AF_INET6)) {
                        return true;
                    }
                    return tryBind(AF_INET);
                }
                return tryBind(AF_UNSPEC);
            }

            [[nodiscard]] std::string RebuildUrl(const std::string &scheme, const std::string &host, int port, const std::string &path) {
                std::string lowerScheme = scheme;
                std::transform(lowerScheme.begin(), lowerScheme.end(), lowerScheme.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

                const bool isIpv6 = host.find(':') != std::string::npos && (host.front() != '[');
                std::string url;
                url.reserve(lowerScheme.size() + host.size() + path.size() + 10);
                url += lowerScheme;
                url += "://";
                if (isIpv6) {
                    url += '[';
                    url += host;
                    url += ']';
                } else {
                    url += host;
                }
                bool defaultPort = (lowerScheme == "http" && port == 80) || (lowerScheme == "https" && port == 443);
                if (!defaultPort) {
                    url += ':';
                    url += std::to_string(port);
                }
                url += path;
                return url;
            }

            [[nodiscard]] int64_t AllocateId() {
                return g_nextId++;
            }

            [[nodiscard]] std::string LocalAddress() {
                char hostname[256] = {};
                if (gethostname(hostname, sizeof(hostname)) == 0) {
                    struct addrinfo hints{}, *info = nullptr;
                    std::memset(&hints, 0, sizeof(hints));
                    hints.ai_family = AF_UNSPEC;
                    if (getaddrinfo(hostname, nullptr, &hints, &info) == 0) {
                        for (struct addrinfo *p = info; p != nullptr; p = p->ai_next) {
                            if (p->ai_family == AF_INET) {
                                char ip[INET_ADDRSTRLEN];
                                const auto *addr = reinterpret_cast<const sockaddr_in *>(p->ai_addr);
                                if (inet_ntop(AF_INET, &addr->sin_addr, ip, sizeof(ip))) {
                                    freeaddrinfo(info);
                                    return std::string(ip);
                                }
                            }
                        }
                        for (struct addrinfo *p = info; p != nullptr; p = p->ai_next) {
                            if (p->ai_family == AF_INET6) {
                                char ip[INET6_ADDRSTRLEN];
                                const auto *addr = reinterpret_cast<const sockaddr_in6 *>(p->ai_addr);
                                if (inet_ntop(AF_INET6, &addr->sin6_addr, ip, sizeof(ip))) {
                                    freeaddrinfo(info);
                                    return "[" + std::string(ip) + "]";
                                }
                            }
                        }
                        freeaddrinfo(info);
                    }
                }
                return "127.0.0.1";
            }

#if defined(_WIN32)

            std::wstring Utf8ToWide(const char *text) {
                if (!text || !text[0]) {
                    return std::wstring();
                }
                int size = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
                if (size <= 0) {
                    return std::wstring();
                }
                std::wstring result(static_cast<std::size_t>(size - 1), 0);
                MultiByteToWideChar(CP_UTF8, 0, text, -1, result.data(), size);
                return result;
            }

            bool HttpGet(const std::string &url, int32_t &statusCode, std::string &body, int64_t &contentLength) {
                std::string scheme, host, path;
                int port = 0;
                if (!ParseUrl(url, scheme, host, port, path)) {
                    return false;
                }
                bool https = (scheme == "HTTPS");

                std::wstring wHost = Utf8ToWide(host.c_str());
                std::wstring wPath = Utf8ToWide(path.c_str());

                HINTERNET hSession = WinHttpOpen(L"QBX64/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
                if (!hSession) {
                    return false;
                }

                HINTERNET hConnect = WinHttpConnect(hSession, wHost.c_str(), static_cast<INTERNET_PORT>(port), 0);
                if (!hConnect) {
                    WinHttpCloseHandle(hSession);
                    return false;
                }

                HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", wPath.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                        https ? WINHTTP_FLAG_SECURE : 0);
                if (!hRequest) {
                    WinHttpCloseHandle(hConnect);
                    WinHttpCloseHandle(hSession);
                    return false;
                }

                bool ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) != 0 &&
                          WinHttpReceiveResponse(hRequest, nullptr) != 0;

                if (ok) {
                    DWORD status = 0;
                    DWORD statusSize = sizeof(status);
                    if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize,
                                            WINHTTP_NO_HEADER_INDEX) != 0) {
                        statusCode = static_cast<int32_t>(status);
                    } else {
                        statusCode = 0;
                    }

                    DWORD cl = 0;
                    DWORD clSize = sizeof(cl);
                    if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &cl, &clSize,
                                            WINHTTP_NO_HEADER_INDEX) != 0) {
                        contentLength = static_cast<int64_t>(cl);
                    } else {
                        contentLength = -1;
                    }

                    char buffer[4096];
                    for (;;) {
                        DWORD avail = 0;
                        if (!WinHttpQueryDataAvailable(hRequest, &avail) || avail == 0) {
                            break;
                        }
                        DWORD toRead = (avail > sizeof(buffer)) ? sizeof(buffer) : avail;
                        DWORD read = 0;
                        if (!WinHttpReadData(hRequest, buffer, toRead, &read) || read == 0) {
                            break;
                        }
                        body.append(buffer, read);
                    }
                }

                WinHttpCloseHandle(hRequest);
                WinHttpCloseHandle(hConnect);
                WinHttpCloseHandle(hSession);
                return ok;
            }

#else

            std::size_t CurlWriteCallback(char *ptr, std::size_t size, std::size_t nmemb, void *userdata) {
                std::string *out = static_cast<std::string *>(userdata);
                out->append(ptr, size * nmemb);
                return size * nmemb;
            }

            bool HttpGet(const std::string &url, int32_t &statusCode, std::string &body, int64_t &contentLength) {
                CURL *curl = curl_easy_init();
                if (!curl) {
                    return false;
                }

                body.clear();
                curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
                curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, CurlWriteCallback);
                curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
                curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
                curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
                curl_easy_setopt(curl, CURLOPT_USERAGENT, "QBX64/1.0");
                curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
                curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
                curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

                CURLcode res = curl_easy_perform(curl);
                bool ok = (res == CURLE_OK);
                if (ok) {
                    long code = 0;
                    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
                    statusCode = static_cast<int32_t>(code);

                    curl_off_t cl = 0;
                    if (curl_easy_getinfo(curl, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &cl) == CURLE_OK && cl >= 0) {
                        contentLength = static_cast<int64_t>(cl);
                    } else {
                        contentLength = static_cast<int64_t>(body.size());
                    }
                }

                curl_easy_cleanup(curl);
                return ok;
            }

#endif

        } // namespace

        TcpConnection::~TcpConnection() {
            CloseSocket(socket);
        }

        void TcpConnection::UpdateBuffer() {
            if (socket == InvalidSocket)
                return;
            constexpr std::size_t BufSize = 4096;
            std::vector<uint8_t> temp(BufSize);
            for (;;) {
                auto bytes = recv(socket, reinterpret_cast<char *>(temp.data()), static_cast<int>(BufSize), 0);
#if defined(_WIN32)
                if (bytes == 0) {
                    connected = false;
                    break;
                }
                if (bytes == SOCKET_ERROR) {
                    int err = WSAGetLastError();
                    if (err == WSAEWOULDBLOCK)
                        break;
                    connected = false;
                    break;
                }
#else
                if (bytes == 0) {
                    connected = false;
                    break;
                }
                if (bytes < 0) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
                        break;
                    connected = false;
                    break;
                }
#endif
                recvBuffer.insert(recvBuffer.end(), temp.begin(), temp.begin() + bytes);
            }
        }

        TcpHostConnection::~TcpHostConnection() {
            CloseSocket(socket);
        }

        UdpConnection::~UdpConnection() {
            CloseSocket(socket);
        }

        void UdpConnection::UpdateBuffer() {
            if (socket == InvalidSocket)
                return;
            constexpr std::size_t BufSize = 65536;
            std::vector<uint8_t> temp(BufSize);
            for (;;) {
                sockaddr_storage srcAddr{};
                socklen_t srcLen = sizeof(srcAddr);
                auto bytes =
                    recvfrom(socket, reinterpret_cast<char *>(temp.data()), static_cast<int>(BufSize), 0, reinterpret_cast<sockaddr *>(&srcAddr), &srcLen);
#if defined(_WIN32)
                if (bytes == 0) {
                    break;
                }
                if (bytes == SOCKET_ERROR) {
                    if (WSAGetLastError() == WSAEWOULDBLOCK)
                        break;
                    break;
                }
#else
                if (bytes == 0) {
                    break;
                }
                if (bytes < 0) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
                        break;
                    break;
                }
#endif
                if (srcLen > 0) {
                    peerAddr = srcAddr;
                    peerAddrLen = srcLen;
                    hasPeer = true;
                    std::string peerIp = FormatPeerIp(srcAddr, srcLen);
                    if (!peerIp.empty()) {
                        host = std::move(peerIp);
                    }
                    uint16_t peerPort = ExtractPeerPort(srcAddr);
                    if (peerPort != 0 && type == Connection::Type::UdpHost) {
                        port = peerPort;
                    }
                }
                recvBuffer.insert(recvBuffer.end(), temp.begin(), temp.begin() + bytes);
            }
        }

        HttpConnection::~HttpConnection() = default;

        void Initialize() {
#if defined(_WIN32)
            if (!g_wsaStarted) {
                if (WSAStartup(MAKEWORD(2, 2), &g_wsaData) == 0) {
                    g_wsaStarted = true;
                }
            }
#else
            if (!g_curlInitialized) {
                if (curl_global_init(CURL_GLOBAL_DEFAULT) == 0) {
                    g_curlInitialized = true;
                }
            }
#endif
        }

        void Shutdown() {
            CloseAll();
#if defined(_WIN32)
            if (g_wsaStarted) {
                WSACleanup();
                g_wsaStarted = false;
            }
#else
            if (g_curlInitialized) {
                curl_global_cleanup();
                g_curlInitialized = false;
            }
#endif
        }

        int64_t OpenClient(std::string_view info) {
            std::string infoUpper = ToUpperCopy(info);
            std::vector<std::string> parts = Split(info, ':');

            if (parts.empty())
                return 0;

            // Bare http:// or https:// URL
            if (infoUpper.starts_with("HTTP://") || infoUpper.starts_with("HTTPS://")) {
                std::string scheme, host, path;
                int port = 0;
                if (!ParseUrl(info, scheme, host, port, path))
                    return 0;

                auto conn = std::make_unique<HttpConnection>();
                conn->id = AllocateId();
                conn->url = RebuildUrl(scheme, host, port, path);
                conn->path = path;

                if (!HttpGet(conn->url, conn->statusCode, conn->body, conn->contentLength))
                    return 0;

                conn->connected = true;

                int64_t handle = ExternalHandle(conn->id);
                {
                    std::lock_guard<std::mutex> lock(g_mutex);
                    g_connections[conn->id] = std::move(conn);
                }
                return handle;
            }

            // HTTP:<url> or HTTPS:<url> prefix form
            if (parts[0] == "HTTP" || parts[0] == "HTTPS") {
                if (parts.size() < 2)
                    return 0;

                std::size_t firstColon = info.find(':');
                if (firstColon == std::string_view::npos)
                    return 0;
                std::string url(info.substr(firstColon + 1));

                // Reject unsupported schemes (e.g. HTTP:ftp://...); missing scheme defaults to http.
                std::string urlUpper = ToUpperCopy(url);
                if (urlUpper.find("://") != std::string::npos && !urlUpper.starts_with("HTTP://") && !urlUpper.starts_with("HTTPS://")) {
                    return 0;
                }
                if (!urlUpper.starts_with("HTTP://") && !urlUpper.starts_with("HTTPS://")) {
                    if (parts[0] == "HTTPS")
                        url = "https://" + url;
                    else
                        url = "http://" + url;
                }

                // Recurse with the full URL form.
                return OpenClient(url);
            }

            // TCP/IP or UDP client: "<proto>:<port>:<host>" (host may contain ':' for IPv6)
            std::size_t firstColon = info.find(':');
            if (firstColon != std::string_view::npos) {
                std::string protoUpper = ToUpperCopy(info.substr(0, firstColon));
                const bool isTcp = (protoUpper == "TCP/IP");
                const bool isUdp = (protoUpper == "UDP");
                if (isTcp || isUdp) {
                    std::string_view rest = info.substr(firstColon + 1);
                    std::size_t secondColon = rest.find(':');
                    if (secondColon == std::string_view::npos)
                        return 0;
                    int port = ParsePort(rest.substr(0, secondColon));
                    if (port < 0)
                        return 0;
                    std::string cleanHost = StripIpv6Brackets(rest.substr(secondColon + 1));
                    if (cleanHost.empty())
                        return 0;

                    struct addrinfo hints{}, *res = nullptr;
                    std::memset(&hints, 0, sizeof(hints));
                    hints.ai_family = AF_UNSPEC;
                    hints.ai_socktype = isUdp ? SOCK_DGRAM : SOCK_STREAM;
                    hints.ai_protocol = isUdp ? IPPROTO_UDP : IPPROTO_TCP;

                    if (getaddrinfo(cleanHost.c_str(), std::to_string(port).c_str(), &hints, &res) != 0)
                        return 0;

                    SocketType sock = InvalidSocket;
                    for (struct addrinfo *rp = res; rp != nullptr; rp = rp->ai_next) {
                        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
                        if (sock == InvalidSocket)
                            continue;
                        SetNonBlocking(sock);
                        if (isUdp) {
                            // Bind ephemeral local port implicitly cleanly via connect() for connected UDP client.
                            if (connect(sock, rp->ai_addr, static_cast<int>(rp->ai_addrlen)) == 0 || IsWouldBlock()) {
                                auto conn = std::make_unique<UdpConnection>(false);
                                conn->id = AllocateId();
                                conn->socket = sock;
                                conn->port = static_cast<uint16_t>(port);
                                conn->host = cleanHost;
                                std::memcpy(&conn->peerAddr, rp->ai_addr, rp->ai_addrlen);
                                conn->peerAddrLen = static_cast<socklen_t>(rp->ai_addrlen);
                                conn->hasPeer = true;
                                conn->connected = true;
                                freeaddrinfo(res);
                                int64_t handle = ExternalHandle(conn->id);
                                {
                                    std::lock_guard<std::mutex> lock(g_mutex);
                                    g_connections[conn->id] = std::move(conn);
                                }
                                return handle;
                            }
                        } else {
                            if (connect(sock, rp->ai_addr, static_cast<int>(rp->ai_addrlen)) == 0 || IsWouldBlock()) {
                                freeaddrinfo(res);
                                auto conn = std::make_unique<TcpConnection>();
                                conn->id = AllocateId();
                                conn->socket = sock;
                                conn->port = static_cast<uint16_t>(port);
                                conn->host = cleanHost;
                                conn->connected = true;
                                int64_t handle = ExternalHandle(conn->id);
                                {
                                    std::lock_guard<std::mutex> lock(g_mutex);
                                    g_connections[conn->id] = std::move(conn);
                                }
                                return handle;
                            }
                        }
                        CloseSocket(sock);
                        sock = InvalidSocket;
                    }
                    freeaddrinfo(res);
                    return 0;
                }
            }

            // Unknown protocol
            return 0;
        }

        int64_t OpenHost(std::string_view info) {
            std::size_t firstColon = info.find(':');
            if (firstColon == std::string_view::npos)
                return 0;
            std::string protoUpper = ToUpperCopy(info.substr(0, firstColon));
            const bool isTcp = (protoUpper == "TCP/IP");
            const bool isUdp = (protoUpper == "UDP");
            if (!isTcp && !isUdp)
                return 0;

            std::string_view rest = info.substr(firstColon + 1);
            std::size_t secondColon = rest.find(':');
            std::string_view portView = (secondColon == std::string_view::npos) ? rest : rest.substr(0, secondColon);
            std::string_view bindHost = (secondColon == std::string_view::npos) ? std::string_view{} : rest.substr(secondColon + 1);

            int port = ParsePort(portView);
            if (port < 0)
                return 0;

            SocketType sock = InvalidSocket;
            uint16_t boundPort = static_cast<uint16_t>(port);
            if (!BindDualStackSocket(isUdp ? SOCK_DGRAM : SOCK_STREAM, isUdp ? IPPROTO_UDP : IPPROTO_TCP, port, bindHost, sock, boundPort)) {
                return 0;
            }

            if (isTcp && listen(sock, SOMAXCONN) != 0) {
                CloseSocket(sock);
                return 0;
            }

            SetNonBlocking(sock);

            if (isUdp) {
                auto conn = std::make_unique<UdpConnection>(true);
                conn->id = AllocateId();
                conn->socket = sock;
                conn->port = boundPort;
                conn->connected = true;
                int64_t handle = ExternalHandle(conn->id);
                {
                    std::lock_guard<std::mutex> lock(g_mutex);
                    g_connections[conn->id] = std::move(conn);
                }
                return handle;
            }

            auto conn = std::make_unique<TcpHostConnection>();
            conn->id = AllocateId();
            conn->socket = sock;
            conn->port = boundPort;
            conn->connected = true;

            int64_t handle = ExternalHandle(conn->id);
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                g_connections[conn->id] = std::move(conn);
            }
            return handle;
        }

        int64_t OpenConnection(int64_t hostHandle) {
            TcpHostConnection *host = dynamic_cast<TcpHostConnection *>(FindConnection(hostHandle));
            if (!host)
                return 0;

            sockaddr_storage clientAddr{};
            socklen_t addrLen = sizeof(clientAddr);
            SocketType clientSock = accept(host->socket, reinterpret_cast<sockaddr *>(&clientAddr), &addrLen);
            if (clientSock == InvalidSocket) {
                return 0;
            }

            SetNonBlocking(clientSock);

            auto conn = std::make_unique<TcpConnection>();
            conn->type = Connection::Type::TcpAccepted;
            conn->id = AllocateId();
            conn->socket = clientSock;
            conn->port = ExtractPeerPort(clientAddr);
            conn->host = FormatPeerIp(clientAddr, addrLen);
            conn->connected = true;

            int64_t handle = ExternalHandle(conn->id);
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                g_connections[conn->id] = std::move(conn);
            }
            return handle;
        }

        QBBool Connected(int64_t handle) {
            Connection *conn = FindConnection(handle);
            if (!conn)
                return QBFalse;

            if (conn->type == Connection::Type::TcpHost || conn->type == Connection::Type::UdpHost || conn->type == Connection::Type::UdpClient) {
                return ToQBBool(conn->connected);
            }

            if (auto *tcp = dynamic_cast<TcpConnection *>(conn)) {
                if (!tcp->connected) {
                    return QBFalse;
                }
                int error = 0;
                socklen_t len = sizeof(error);
                if (getsockopt(tcp->socket, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&error), &len) == 0) {
                    if (error != 0) {
                        tcp->connected = false;
                        return QBFalse;
                    }
                }
                return QBTrue;
            }

            if (auto *http = dynamic_cast<HttpConnection *>(conn)) {
                return ToQBBool(http->connected);
            }

            return QBFalse;
        }

        DString ConnectionAddress(int64_t handle) {
            Connection *conn = FindConnection(handle);
            if (!conn) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return DString("");
            }

            if (auto *tcp = dynamic_cast<TcpConnection *>(conn)) {
                std::string s = "TCP/IP:" + std::to_string(tcp->port) + ":" + tcp->host;
                return DString(s);
            }

            if (auto *host = dynamic_cast<TcpHostConnection *>(conn)) {
                std::string s = "TCP/IP:" + std::to_string(host->port) + ":" + LocalAddress();
                return DString(s);
            }

            if (auto *udp = dynamic_cast<UdpConnection *>(conn)) {
                const std::string addr = udp->host.empty() ? LocalAddress() : udp->host;
                std::string s = "UDP:" + std::to_string(udp->port) + ":" + addr;
                return DString(s);
            }

            if (auto *http = dynamic_cast<HttpConnection *>(conn)) {
                std::string s = "HTTP:" + http->url;
                return DString(s);
            }

            Error::Raise(Error::Code::BadFileNameOrNumber);
            return DString("");
        }

        int32_t StatusCode(int64_t handle) {
            Connection *conn = FindConnection(handle);
            if (!conn || conn->type != Connection::Type::HttpClient) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            auto *http = static_cast<HttpConnection *>(conn);
            return http->statusCode;
        }

        int64_t Lof(int64_t handle) {
            Connection *conn = FindConnection(handle);
            if (!conn) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }

            if (auto *tcp = dynamic_cast<TcpConnection *>(conn)) {
                tcp->UpdateBuffer();
                return static_cast<int64_t>(tcp->recvBuffer.size());
            }

            if (auto *udp = dynamic_cast<UdpConnection *>(conn)) {
                udp->UpdateBuffer();
                return static_cast<int64_t>(udp->recvBuffer.size());
            }

            if (auto *http = dynamic_cast<HttpConnection *>(conn)) {
                return http->contentLength;
            }

            return 0;
        }

        QBBool Eof(int64_t handle) {
            Connection *conn = FindConnection(handle);
            if (!conn) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return QBTrue;
            }

            if (auto *tcp = dynamic_cast<TcpConnection *>(conn)) {
                tcp->UpdateBuffer();
                return ToQBBool(tcp->recvBuffer.empty() && !tcp->connected);
            }

            if (auto *udp = dynamic_cast<UdpConnection *>(conn)) {
                udp->UpdateBuffer();
                return ToQBBool(udp->recvBuffer.empty() && !udp->connected);
            }

            if (auto *http = dynamic_cast<HttpConnection *>(conn)) {
                return ToQBBool(http->readPos >= http->body.size());
            }

            return QBTrue;
        }

        DString GetString(int64_t handle) {
            Connection *conn = FindConnection(handle);
            if (!conn) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return DString("");
            }

            if (auto *tcp = dynamic_cast<TcpConnection *>(conn)) {
                tcp->UpdateBuffer();
                if (tcp->recvBuffer.empty()) {
                    if (!tcp->connected)
                        tcp->eof = true;
                    return DString("");
                }
                DString result(std::string(reinterpret_cast<const char *>(tcp->recvBuffer.data()), tcp->recvBuffer.size()));
                tcp->recvBuffer.clear();
                if (!tcp->connected)
                    tcp->eof = true;
                return result;
            }

            if (auto *udp = dynamic_cast<UdpConnection *>(conn)) {
                udp->UpdateBuffer();
                if (udp->recvBuffer.empty()) {
                    return DString("");
                }
                DString result(reinterpret_cast<const char *>(udp->recvBuffer.data()), static_cast<int64_t>(udp->recvBuffer.size()));
                udp->recvBuffer.clear();
                return result;
            }

            if (auto *http = dynamic_cast<HttpConnection *>(conn)) {
                if (http->readPos >= http->body.size()) {
                    http->eof = true;
                    return DString("");
                }
                std::string_view sv(http->body.data() + http->readPos, http->body.size() - http->readPos);
                http->readPos = http->body.size();
                return DString(sv.data(), static_cast<int64_t>(sv.size()));
            }

            Error::Raise(Error::Code::BadFileNameOrNumber);
            return DString("");
        }

        void GetBytes(int64_t handle, void *buffer, std::size_t size) {
            if (!buffer || size == 0)
                return;
            std::memset(buffer, 0, size);

            Connection *conn = FindConnection(handle);
            if (!conn) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }

            if (auto *tcp = dynamic_cast<TcpConnection *>(conn)) {
                tcp->UpdateBuffer();
                std::size_t toRead = std::min(size, tcp->recvBuffer.size());
                std::memcpy(buffer, tcp->recvBuffer.data(), toRead);
                tcp->recvBuffer.erase(tcp->recvBuffer.begin(), tcp->recvBuffer.begin() + static_cast<std::ptrdiff_t>(toRead));
                if (toRead < size)
                    tcp->eof = true;
                return;
            }

            if (auto *udp = dynamic_cast<UdpConnection *>(conn)) {
                udp->UpdateBuffer();
                std::size_t toRead = std::min(size, udp->recvBuffer.size());
                std::memcpy(buffer, udp->recvBuffer.data(), toRead);
                udp->recvBuffer.erase(udp->recvBuffer.begin(), udp->recvBuffer.begin() + static_cast<std::ptrdiff_t>(toRead));
                return;
            }

            if (auto *http = dynamic_cast<HttpConnection *>(conn)) {
                std::size_t available = (http->readPos < http->body.size()) ? (http->body.size() - http->readPos) : 0;
                std::size_t toRead = std::min(size, available);
                if (toRead > 0) {
                    std::memcpy(buffer, http->body.data() + http->readPos, toRead);
                    http->readPos += toRead;
                }
                if (http->readPos >= http->body.size() && toRead < size) {
                    http->eof = true;
                }
                return;
            }

            Error::Raise(Error::Code::BadFileNameOrNumber);
        }

        void PutString(int64_t handle, const DString &data) {
            PutBytes(handle, data.Data(), static_cast<std::size_t>(data.Length()));
        }

        void PutBytes(int64_t handle, const void *data, std::size_t size) {
            if (!data || size == 0)
                return;

            Connection *conn = FindConnection(handle);
            if (!conn) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }

            if (auto *udp = dynamic_cast<UdpConnection *>(conn)) {
                const char *ptr = static_cast<const char *>(data);
                int toSend = (size > static_cast<std::size_t>(std::numeric_limits<int>::max())) ? std::numeric_limits<int>::max() : static_cast<int>(size);
                if (udp->type == Connection::Type::UdpClient) {
                    send(udp->socket, ptr, toSend, 0);
                } else if (udp->hasPeer) {
                    sendto(udp->socket, ptr, toSend, 0, reinterpret_cast<const sockaddr *>(&udp->peerAddr), udp->peerAddrLen);
                }
                return;
            }

            auto *tcp = dynamic_cast<TcpConnection *>(conn);
            if (!tcp) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }

            const char *ptr = static_cast<const char *>(data);
            std::size_t remaining = size;
            while (remaining > 0) {
                int toSend =
                    (remaining > static_cast<std::size_t>(std::numeric_limits<int>::max())) ? std::numeric_limits<int>::max() : static_cast<int>(remaining);
                int sent = send(tcp->socket, ptr, toSend, 0);
                if (sent < 0) {
                    if (IsWouldBlock())
                        break;
                    tcp->connected = false;
                    return;
                }
                ptr += sent;
                remaining -= static_cast<std::size_t>(sent);
            }
        }

        void Close(int64_t handle) {
            if (handle >= 0)
                return;
            int64_t id = InternalId(handle);
            std::lock_guard<std::mutex> lock(g_mutex);
            g_connections.erase(id);
        }

        void CloseAll() {
            std::lock_guard<std::mutex> lock(g_mutex);
            g_connections.clear();
        }

        DString EncodeURL(std::string_view url) {
            static const char *safe = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.~;/?:@&=+$,";
            std::string out;
            out.reserve(url.size());
            for (unsigned char c : url) {
                if (std::strchr(safe, static_cast<int>(c)) != nullptr) {
                    out += static_cast<char>(c);
                } else {
                    char hex[4];
                    std::snprintf(hex, sizeof(hex), "%%%02X", c);
                    out += hex;
                }
            }
            return DString(out);
        }

        DString DecodeURL(std::string_view url) {
            std::string out;
            out.reserve(url.size());
            for (std::size_t i = 0; i < url.size(); ++i) {
                char c = url[i];
                if (c == '%' && i + 2 < url.size()) {
                    auto hexVal = [](char ch) -> int {
                        if (ch >= '0' && ch <= '9')
                            return ch - '0';
                        if (ch >= 'a' && ch <= 'f')
                            return ch - 'a' + 10;
                        if (ch >= 'A' && ch <= 'F')
                            return ch - 'A' + 10;
                        return -1;
                    };
                    int h1 = hexVal(url[i + 1]);
                    int h2 = hexVal(url[i + 2]);
                    if (h1 >= 0 && h2 >= 0) {
                        out += static_cast<char>((h1 << 4) | h2);
                        i += 2;
                        continue;
                    }
                }
                out += c;
            }
            return DString(out);
        }

    } // namespace Network

} // namespace QBX
