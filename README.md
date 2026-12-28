# High-Throughput URL Shortener with Protection Layers (C++20)

A zero-dependency, multi-threaded **C++20** HTTP URL shortener built with a 64-shard concurrent store, token-bucket rate limiting, and SSRF URL validation.

## Architecture

- **64-Shard Store (`ShardedUrlStore`):** Uses `std::shared_mutex` per shard for concurrent reads and low-contention Base62-encoded writes.
- **Protection Layers:**
  - **Token-Bucket Rate Limiter:** 64-shard per-IP limiter returning `429 Too Many Requests` + `Retry-After`.
  - **SSRF & Scheme Guard:** Allows only `http`/`https`, caps URLs at 2048 bytes, and blocks `localhost`, `.local`, loopback, and private IPv4 ranges (`10.0.0.0/8`, `172.16.0.0/12`, `192.168.0.0/16`, `169.254.0.0/16`).
  - **Bounded Worker Queue & Payload Cap:** Rejects oversized requests (`413`) and sheds load (`503`) under saturation.

## Build & Run

```bash
make test          # Compile and run unit + 8-thread concurrency tests
make               # Build ./url_shortener
./url_shortener    # Listens on 0.0.0.0:8080
```

## Endpoints

- `GET /health` → `200 {"status":"ok"}`
- `POST /shorten` with `{"url":"https://example.com"}` → `201 {"code":"...","shortUrl":"..."}`
- `GET /:code` → `302 Found` (`Location` header)
