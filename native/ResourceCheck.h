#pragma once
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

namespace bss
{
inline bool matchesDigest(std::vector<unsigned char> &data, std::string_view expected)
{
    unsigned char hash[32]{};
    BCRYPT_ALG_HANDLE alg{};
    BCRYPT_HASH_HANDLE ctx{};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
        return false;
    const bool ok = BCryptCreateHash(alg, &ctx, nullptr, 0, nullptr, 0, 0) == 0 &&
                    BCryptHashData(ctx, data.data(), static_cast<ULONG>(data.size()), 0) == 0 &&
                    BCryptFinishHash(ctx, hash, sizeof(hash), 0) == 0;
    if (ctx)
        BCryptDestroyHash(ctx);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!ok)
        return false;
    std::string digest;
    for (auto b : hash)
        digest += std::format("{:02x}", b);
    return digest == expected;
}

inline bool verifiedResource(const char *path, unsigned size, std::string_view expected)
{
    // Read the effective resource. Check the complete file, including its length.
    RE::BSResourceNiBinaryStream stream(path);
    std::vector<unsigned char> data(size);
    unsigned char extra{};
    if (!stream.good() || !stream.read(data.data(), static_cast<std::uint32_t>(data.size())) || stream.get(extra)) {
        spdlog::warn("DD script fingerprint failed: {} missing, unreadable or length differs from {}", path, size);
        return false;
    }
    if (!matchesDigest(data, expected)) {
        spdlog::warn("DD script fingerprint failed: {} SHA-256 mismatch or hash unavailable", path);
        return false;
    }
    return true;
}
}
