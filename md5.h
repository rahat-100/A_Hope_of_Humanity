#ifndef MD5_H_INCLUDED
#define MD5_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

/* Compute MD5 digest of a file (streamed in chunks).
   Returns 0 on success, -1 if the file cannot be opened. */
int md5_file(const char *filename, unsigned char digest[16]);

/* Compute MD5 digest of a NUL-terminated string. */
void md5_string(const char *str, unsigned char digest[16]);

/* Convert a 16-byte MD5 digest to a 32-character lowercase hex string
   (null-terminated). The hex buffer must be at least 33 bytes. */
void md5_hex(const unsigned char digest[16], char hex[33]);

/* Salted MD5 password hash.
   output = hex(MD5(username || salt || password)), null-terminated.
   outputSize must be at least 33 bytes. */
void md5_hash_password(const char *username, const char *salt,
                       const char *password, char *output, size_t outputSize);

#endif /* MD5_H_INCLUDED */
