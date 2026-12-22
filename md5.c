/* =========================================================================
   md5.c — MD5 message-digest algorithm (RFC 1321)
   
   Standalone, dependency-free MD5 implementation for the
   "A Hope of Humanity" NGO management project.
   
   NOTE: MD5 is a one-way cryptographic hash, not encryption. It is used
   here for password hashing and data-integrity checks. It cannot be
   reversed to recover the original input.
   ========================================================================= */

#include "md5.h"

#include <stdio.h>
#include <string.h>

#define MD5_F(x, y, z) (((x) & (y)) | ((~(x)) & (z)))
#define MD5_G(x, y, z) (((x) & (z)) | ((y) & (~(z))))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | (~(z))))

static const uint32_t md5_k[64] = {
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
    0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
    0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
    0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
    0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
    0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
    0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
    0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
    0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
    0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
    0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
    0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
    0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
    0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
    0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};

static const uint32_t md5_r[64] = {
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

typedef struct {
    uint32_t lo, hi;
    uint32_t a, b, c, d;
    unsigned char buffer[64];
} MD5_CTX;


static uint32_t left_rotate(uint32_t x, uint32_t c) {
    return (x << c) | (x >> (32 - c));
}

static void md5_transform(MD5_CTX *ctx, const unsigned char *block) {
    uint32_t a = ctx->a, b = ctx->b, c = ctx->c, d = ctx->d;
    uint32_t M[16];
    int i;

    for (i = 0; i < 16; i++) {
        M[i] = (uint32_t)block[i * 4]       |
               ((uint32_t)block[i * 4 + 1] << 8) |
               ((uint32_t)block[i * 4 + 2] << 16) |
               ((uint32_t)block[i * 4 + 3] << 24);
    }

    for (i = 0; i < 64; i++) {
        uint32_t f, g;
        if (i < 16) { f = MD5_F(b, c, d); g = (uint32_t)i; }
        else if (i < 32) { f = MD5_G(b, c, d); g = (5 * i + 1) % 16; }
        else if (i < 48) { f = MD5_H(b, c, d); g = (3 * i + 5) % 16; }
        else { f = MD5_I(b, c, d); g = (7 * i) % 16; }

        uint32_t temp = d;
        d = c;
        c = b;
        b = b + left_rotate(a + f + md5_k[i] + M[g], md5_r[i]);
        a = temp;
    }

    ctx->a += a;
    ctx->b += b;
    ctx->c += c;
    ctx->d += d;
}

void md5_init(MD5_CTX *ctx) {
    ctx->lo = 0;
    ctx->hi = 0;
    ctx->a = 0x67452301;
    ctx->b = 0xefcdab89;
    ctx->c = 0x98badcfe;
    ctx->d = 0x10325476;
}

void md5_update(MD5_CTX *ctx, const unsigned char *data, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        ctx->buffer[ctx->lo++] = data[i];
        if (ctx->lo == 64) {
            md5_transform(ctx, ctx->buffer);
            ctx->lo = 0;
            ctx->hi++;
        }
    }
}

void md5_final(MD5_CTX *ctx, unsigned char digest[16]) {
    uint32_t lo = ctx->lo, hi = ctx->hi;
    uint64_t total_bits = ((uint64_t)hi * 64 + (uint64_t)lo) * 8;

    ctx->buffer[lo++] = 0x80;
    if (lo > 56) {
        while (lo < 64) ctx->buffer[lo++] = 0;
        md5_transform(ctx, ctx->buffer);
        lo = 0;
    }
    while (lo < 56) ctx->buffer[lo++] = 0;

    for (int i = 0; i < 8; i++) {
        ctx->buffer[56 + i] = (unsigned char)((total_bits >> (8 * i)) & 0xFF);
    }
    md5_transform(ctx, ctx->buffer);

    for (int i = 0; i < 4; i++) {
        digest[i * 4]     = (unsigned char)((ctx->a >> (8 * i)) & 0xFF);
        digest[i * 4 + 1] = (unsigned char)((ctx->b >> (8 * i)) & 0xFF);
        digest[i * 4 + 2] = (unsigned char)((ctx->c >> (8 * i)) & 0xFF);
        digest[i * 4 + 3] = (unsigned char)((ctx->d >> (8 * i)) & 0xFF);
    }
}

int md5_file(const char *filename, unsigned char digest[16]) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) return -1;

    MD5_CTX ctx;
    md5_init(&ctx);

    unsigned char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), file)) > 0) {
        md5_update(&ctx, buf, n);
    }
    fclose(file);

    md5_final(&ctx, digest);
    return 0;
}

void md5_string(const char *str, unsigned char digest[16]) {
    MD5_CTX ctx;
    md5_init(&ctx);
    md5_update(&ctx, (const unsigned char *)str, strlen(str));
    md5_final(&ctx, digest);
}

void md5_hex(const unsigned char digest[16], char hex[33]) {
    for (int i = 0; i < 16; i++) {
        sprintf(hex + 2 * i, "%02x", digest[i]);
    }
    hex[32] = '\0';
}

void md5_hash_password(const char *username, const char *salt,
                       const char *password, char *output, size_t outputSize) {
    unsigned char digest[16];
    char hex[33];
    char combined[256];

    size_t usernameLen = username ? strlen(username) : 0;
    size_t saltLen     = salt     ? strlen(salt)     : 0;
    size_t passwordLen = password ? strlen(password) : 0;
    size_t totalLen = usernameLen + saltLen + passwordLen;

    if (totalLen >= sizeof(combined)) totalLen = sizeof(combined) - 1;

    size_t pos = 0;
    if (usernameLen > 0) {
        memcpy(combined + pos, username, usernameLen);
        pos += usernameLen;
    }
    if (saltLen > 0 && pos < sizeof(combined)) {
        size_t copy = saltLen;
        if (pos + copy > sizeof(combined)) copy = sizeof(combined) - pos;
        memcpy(combined + pos, salt, copy);
        pos += copy;
    }
    if (passwordLen > 0 && pos < sizeof(combined)) {
        size_t copy = passwordLen;
        if (pos + copy > sizeof(combined)) copy = sizeof(combined) - pos;
        memcpy(combined + pos, password, copy);
        pos += copy;
    }
    combined[pos] = '\0';

    md5_string(combined, digest);
    md5_hex(digest, hex);

    if (outputSize > 0) {
        size_t copy = 32;
        if (copy >= outputSize) copy = outputSize - 1;
        memcpy(output, hex, copy);
        output[copy] = '\0';
    }
}

