# Roadmap

These are planned features, not APIs available in the current source. Priorities:

1. **Async HTTP client.** A coroutine-based client that fits the existing Asio executor and TLS model.
2. **WebSockets.** Connection upgrades and messaging with clear ownership and cancellation.
3. **Small built-in middleware collection.** Start with CORS; keep the existing custom middleware API as the foundation.
4. **Further static-file support.** Conditional requests, optional bounded memory serving, byte ranges, or compression can build on the current middleware as needed.

Individual file responses and basic static-directory middleware exist today.
See [static files](static-files.md) for the implemented GET/HEAD, index, MIME, and
path-handling behavior. CORS remains planned.
