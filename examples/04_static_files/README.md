# Static files

A small ready-to-serve site on port 8084. The checked-in `public/` bundle contains
HTML, CSS, JavaScript, an SVG, an encoded-filename example, and a nested index page.
No Node.js, package installation, or frontend compilation is required. CMake copies
the bundle into `public/` beside the executable whenever this target is built.

From the repository root, with `VCPKG_ROOT` configured:

```sh
cmake --preset vcpkg-release -Dmoji_BUILD_EXAMPLES=ON
cmake --build --preset vcpkg-release --target 04_static_files --parallel
./build/vcpkg-release/examples/04_static_files/04_static_files
```

Open <http://localhost:8084/>. It redirects to `/assets/`. The browser loads local
CSS/JavaScript and the button fetches `/api/info` from an ordinary route in the same
process. CORS configuration is unnecessary for these same-origin requests.

Use the `release` preset instead for automatic Boost source acquisition. A standalone
build also works:

```sh
cmake -S examples/04_static_files -B build/standalone/04_static_files \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/standalone/04_static_files --parallel
./build/standalone/04_static_files/04_static_files
```

By default, the program finds `public/` relative to its executable path, rather than
your working directory. Invoke it using a relative or absolute executable path as
above. To serve another bundle, or when invoking the binary through `PATH`, provide
the public directory explicitly:

```sh
./build/vcpkg-release/examples/04_static_files/04_static_files /absolute/path/to/public
```

The relevant application code is:

```cpp
app.use(moji::static_files("/assets", public_root));
```

This mount owns matching GET/HEAD requests, including missing files. Other paths
and methods proceed through the chain. `/api/info` and `/health` demonstrate that
normal routes remain usable outside the mount. The first middleware adds
`X-Example: static-files`, including to middleware error responses.

In another terminal:

```sh
curl -i http://localhost:8084/assets/
curl -I http://localhost:8084/assets/styles.css
curl -i http://localhost:8084/assets/guide
curl -i 'http://localhost:8084/assets/hello%20world.txt'
curl -I http://localhost:8084/assets/missing.txt
curl -i http://localhost:8084/api/info
curl -i http://localhost:8084/assets-other/styles.css
curl --path-as-is -i 'http://localhost:8084/assets/%2e%2e/secret.txt'
curl --path-as-is -i 'http://localhost:8084/assets/a%2Fb.txt'
```

Expected results: 200 HTML, 200 headers without a body, 301 directory redirect,
200 text, 404 headers without a body, 200 JSON, 404 outside the mount, and two 403
responses for rejected paths. HEAD's Content-Length describes the corresponding
GET body, not bytes transferred by HEAD.

Edit the source assets and rebuild the target to refresh the copied bundle. There
is no frontend bundler or live-reload process. `copy_directory` updates files but
does not prune assets removed from the source; remove obsolete copied files when
changing a bundle. Ctrl+C requests immediate application shutdown.

See [static-file behavior and limits](../../docs/static-files.md) before choosing a
public root. The directory must be controlled by the application/deployment;
there is no protection against hostile concurrent filesystem mutation.
