# Static files

`static_files()` creates ordinary middleware. It maps a URL mount to a directory
and reuses the existing file-response writer over HTTP or HTTPS.

```cpp
#include <moji/app.h>

moji::App app;
app.use(moji::static_files("/assets", "./public"));
app.get("/api/hello", [](moji::Context&) { return moji::Json{{"message", "hello"}}; });
app.init();
```

`/assets/styles.css` selects `./public/styles.css`. The relative root is resolved
against the working directory **when the middleware is created**, not on each
request. A missing/non-directory root fails registration. The mount must be an
absolute URL path without a query or fragment; trailing slashes are removed.

## Request behavior

| Request | Result |
|---|---|
| GET under the mount | Serve a regular file |
| HEAD under the mount | Same representation headers/length, without body bytes |
| Existing directory without a trailing slash | 301 to the trailing-slash path |
| Directory with trailing slash | Serve its `index.html`, or 404 |
| Missing file or unsuitable file type | 404 |
| Rejected path, escaping symlink, or permission denial | 403 |
| Other filesystem failure | Generic 500 |
| Path outside the mount or method other than GET/HEAD | Await `next()` |

The mount matches a complete path boundary: `/assets-other` is outside `/assets`.
A matching GET/HEAD owns the request, including missing-file errors; it does not
fall through to a same-path route. Register narrowly scoped mounts to keep API
routes outside them. A mount at `/` owns all GET/HEAD paths reaching it.

Directory redirects use the path plus `/`; they do not retain query parameters.
Other file selection ignores the query. There are no generated directory listings,
SPA fallback, byte ranges, ETags, conditional 304 responses, or automatic compression.
Those features are not implied by basic file serving.

## URL and filesystem handling

The middleware uses Boost.URL through the existing private URL helpers. Encoded
segments are split before being decoded once. A space can be written as `%20`;
literal `+` stays a plus. Decoded `/`, backslash, NUL, and segments beginning with
`.` are rejected. This blocks `.`/`..` traversal and dotfiles, including `.env`,
`.git`, and `.well-known`. Do not place secrets in a public root.

Canonical filesystem paths are compared by components, so a sibling directory
such as `public-other` is not beneath `public`. Symlinks are allowed only when
their resolved target remains inside the configured root and outside hidden
subpaths. This check also applies to directory index files.

**The root and its directory tree must be controlled by the application or
deployment.** Validation and the writer's file open are separate operations. This
is not a filesystem sandbox against an attacker concurrently replacing directories,
files, or symlinks. Do not mount an upload directory writable by untrusted users.
Changes to the configured root itself require registering a new middleware/app;
there is no mount hot-reload mechanism.

## Responses and performance

The middleware infers common HTML, CSS, JavaScript, JSON, text, image, PDF, WebAssembly,
and web-font MIME types. Unknown extensions use `application/octet-stream`.
Successful file selections set `X-Content-Type-Options: nosniff`. Individual
`Response::file()` calls still require application-selected content types.

Only file selection happens in middleware; the session opens the file and writes
a Beast file-body response. The implementation does not read the entire file into
an application cache. Filesystem metadata/open/read operations can block the I/O
worker even though socket writes are asynchronous. Normal OS filesystem caching
still applies, but neither RAM residency nor zero-copy transfer is guaranteed.

HEAD suppresses the response body in the session writer, including for 404 and
other error responses. Content-Length describes the corresponding representation.
The router does not automatically translate HEAD into GET for ordinary routes;
the static middleware handles HEAD explicitly.

If a selected file disappears before the writer opens it, the writer generates
a normal error response while retaining existing middleware headers and correct
keep-alive/HEAD framing. Missing files map to 404, permission failures to 403,
and other open failures to 500.

No browser/CDN cache policy is imposed. Add an application policy before this
middleware if desired:

```cpp
app.use([](moji::Context& ctx, moji::Next next)
        -> moji::Async<void> {
    if (ctx.request().path().starts_with("/assets/")) {
        ctx.response().header("Cache-Control", "no-store"); // Example development policy.
    }
    co_await next();
});
app.use(moji::static_files("/assets", "./public"));
```

For a complete ready-to-serve bundle and build/run commands, see
[04_static_files](../examples/04_static_files/README.md). The current implementation
does not add CORS middleware; same-origin pages and APIs do not require it.
