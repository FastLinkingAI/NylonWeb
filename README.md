# NylonWeb

NylonWeb is a lightweight router management web UI written in C, integrated with lighttpd via
FastCGI. Its architecture is modeled after OpenWrt's LuCI, but it uses a custom-built `cREST`
RESTful framework paired with `cJSON`, and integrates OpenWrt's official `libubox` / `libuci`
libraries so the backend can actually read and write UCI-style configuration files
(`/etc/config/*`) instead of just returning mock data. The frontend is a Vue 3 SPA, with a UI
style inspired by
[luci-theme-privaterouter](https://github.com/torguardvpn/luci-theme-privaterouter/).

> Built and end-to-end verified locally using Docker Desktop (WSL2 integration). See the
> "Docker Verification Steps" section below for details.

## Table of Contents

- [System Overview](#system-overview)
- [Project Structure](#project-structure)
- [REST API Overview](#rest-api-overview)
- [Cloning](#cloning)
- [Local Build (without Docker)](#local-build-without-docker)
- [Docker Verification Steps](#docker-verification-steps)
- [Integrating into a Production OpenWrt Environment](#integrating-into-a-production-openwrt-environment)
- [Known Limitations](#known-limitations)

## System Overview

### Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                       Browser (Vue3 SPA)                         │
│  Login / Dashboard / Wifi / Network / Firewall / Devices / System │
└───────────────────────────────┬───────────────────────────────────┘
                                 │ HTTP(S) 8080 / 443
┌────────────────────────────────▼───────────────────────────────────┐
│                              lighttpd                              │
│   - Static files (/var/www/public): Vue3 build output              │
│   - /rest/*  → mod_fastcgi → unix socket (/tmp/nylonweb_cgi.sock)   │
└────────────────────────────────┬───────────────────────────────────┘
                                 │ FastCGI
┌────────────────────────────────▼───────────────────────────────────┐
│                        nylonweb_cgi (C / cREST)                    │
│  cREST_dispatch(): parses PATH_INFO / METHOD / QUERY / JSON body   │
│  Routes to 7 Controllers:                                          │
│    /system  /network  /wifi  /firewall  /device  /user  /status    │
│  Each Controller calls libuci via UciUtil.c to read/write config   │
└────────────────────────────────┬───────────────────────────────────┘
                                 │ libuci / libubox
┌────────────────────────────────▼───────────────────────────────────┐
│                  /etc/config/{system,network,wireless,             │
│                     firewall,dhcp,users}   (UCI config files)      │
└──────────────────────────────────────────────────────────────────┘
```

### Core Components

| Component | Description |
|---|---|
| `packges/cJSON` | Third-party JSON parsing/generation library (`libcjson`), used by `cREST` and the CGI. |
| `packges/cREST` | Custom-built C RESTful framework (`libcrest`). Responsible for parsing a `Request` (method / path / query / form parameters / JSON) from FastCGI environment variables and the request body, and provides helper functions such as `cREST_set_json_response` and `cREST_set_error_response` to build a `Response`. Supports GET / POST / PUT / PATCH / DELETE. |
| `cgi/src/UciUtil.c` | Wraps OpenWrt's `libuci`, providing high-level functions such as "UCI package → JSON", "set a single field", and "add/remove a section", used by each Controller. |
| `cgi/src/*Controller.c` | 7 business-logic Controllers (System / Network / Wifi / Firewall / Device / User / Status), each corresponding to `/etc/config/*` or `/proc/*`. |
| `cgi/src/main.c` | The FastCGI main program (`nylonweb_cgi`), registers the Controllers and enters the `FCGX_Accept` loop. |
| `webui/` | A Vue 3 + vue-router SPA with a Material Design 3-style theme, including light/dark mode switching. |
| `test/uci-config/` | Simulated `/etc/config/*` configuration files (system / network / wireless / firewall / dhcp / users), allowing the Docker container to verify read/write behavior without a real OpenWrt device. |
| `cgi/conf/lighttpd.conf` | lighttpd configuration: static files, `mod_fastcgi` proxying `/rest` to the CGI, `mod_openssl` for HTTPS. |

### Login

The Web UI has a built-in login page that calls `/rest/user` (`action=login`) to verify
credentials against `/etc/config/users` (the mock file includes a built-in `admin` /
`admin123` account). After a successful login, the frontend stores a token in `localStorage`,
and `vue-router` navigation guards protect the other pages.

## Project Structure

```
NylonWeb/
├── Makefile                  # Single build entry point (cjson → crest → cgi),
│                              # plus docker-build/docker-run targets - no per-subdir
│                              # Makefile, so the whole tree can be dropped
│                              # as-is into a meta-openwrt / OpenWrt package feed
├── packges/
│   ├── cJSON/                # Third-party JSON library (git submodule)
│   └── cREST/                # Custom RESTful framework (git submodule)
│       ├── cREST.h / cREST.c
│       ├── Makefile
│       └── apps/example/     # Usage example
├── cgi/
│   ├── include/               # Headers for Controllers / UciUtil
│   ├── src/                   # Implementations of Controllers / UciUtil / main.c
│   └── conf/
│       └── lighttpd.conf      # lighttpd config (merge into the target's own conf.d)
├── test/                       # Docker-based local/dev verification (not needed on-device)
│   ├── Dockerfile
│   ├── Dockerfile.dockerignore
│   └── uci-config/             # Simulated /etc/config/*
└── webui/                     # Vue3 SPA
    ├── src/{views,components,router,services,assets}
    └── vue.config.js
```

## REST API Overview

All API paths are prefixed with `/rest` (proxied into FastCGI by lighttpd); both requests and
responses are JSON.

| Controller | Path | Corresponding Config | Supported Methods |
|---|---|---|---|
| System | `/rest/system` | `/etc/config/system` | GET, PATCH |
| Network | `/rest/network` | `/etc/config/network` | GET, PATCH |
| Wifi | `/rest/wifi` | `/etc/config/wireless` | GET, PATCH |
| Firewall | `/rest/firewall` | `/etc/config/firewall` | GET, POST, PATCH, DELETE |
| Device | `/rest/device` | `/etc/config/dhcp` (`host` section) | GET, POST, DELETE |
| User | `/rest/user` | `/etc/config/users` | POST (login / change-password) |
| Status | `/rest/status` | `/proc/uptime`, `/proc/meminfo`, etc. | GET |

Each UCI section in the response includes a `ref` field (named sections use the name, anonymous
sections use `@type[index]`); the frontend uses this `ref` to specify which section to operate on
when performing PATCH/DELETE.

## Cloning

`packges/cJSON` and `packges/cREST` are tracked as **git submodules**. Clone with
`--recurse-submodules`, or initialize them afterwards:

```bash
git clone --recurse-submodules <this-repo-url>

# ...or, if already cloned without submodules:
git submodule update --init --recursive
```

If these directories are left empty, both `make all` and `docker build` will fail because
`cJSON.h` / `cREST.h` won't be present.

## Local Build (without Docker)

Requires `libuci` / `libubox` (OpenWrt) as well as `libfcgi`, `build-essential`, `cmake`,
`pkg-config`, and `libjson-c-dev`.

```bash
# Build and install cJSON + cREST into /usr/local, then compile nylonweb_cgi
make all

# Install nylonweb_cgi into /usr/local/bin
make install

# Build the Vue3 frontend (requires Node 20+ to be installed first)
make webui

# Clean everything
make clean
```

## Docker Verification Steps

> The following steps have been successfully executed locally (WSL2 + Docker Desktop WSL
> integration).

### 1. Confirm Docker is available

```bash
docker version
docker info
```

If you see `permission denied ... docker.sock` in WSL, it means the current shell session
hasn't yet picked up the newly added `docker` group (WSL integration adds the user to the
`docker` group, but existing terminal sessions need to log in again, or you can use
`sg docker -c "..."` to apply the group permission immediately).

### 2. Build the image

```bash
cd NylonWeb

# Either use the Makefile target...
make docker-run

# ...or build/run manually. The build context is the repo root (the
# Dockerfile COPYs webui/, packges/, cgi/, test/uci-config/, ...), only the
# Dockerfile itself lives under test/:
docker build -f test/Dockerfile -t nylonweb:test .
```

Build flow (inside `test/Dockerfile`):

1. **webui-builder** stage: `node:20`, runs `npm ci && npm run build` to produce `webui/dist`.
2. **runtime** stage: `ubuntu:22.04`
   - Compiles `lighttpd-1.4.76` (with OpenSSL) and `fcgi2` from source.
   - Uses `git clone` + `cmake` to build and install OpenWrt's official `libubox` and `uci`
     (requires `libjson-c-dev` to provide `pkg-config --exists json-c`; otherwise `libubox`'s
     CMake configuration will fail).
   - Copies the project source code and runs `make all && make install` from the root
     directory, producing `/usr/local/bin/nylonweb_cgi`.
   - Copies `test/uci-config/*` into `/etc/config/` to simulate an OpenWrt configuration
     environment.
   - Copies the static files produced by the `webui-builder` stage into `/var/www/public/`.
   - Generates a self-signed SSL certificate at build time into
     `/etc/lighttpd/ssl/server.pem`.
   - Copies `cgi/conf/lighttpd.conf`, exposing `8080` (HTTP) and `443` (HTTPS).

Measured build time (cold cache, including compiling lighttpd/fcgi2/libubox/uci) is about
3–4 minutes.

### 3. Start the container

```bash
docker run -d --name nylonweb \
  -p 18080:8080 -p 18443:443 \
  nylonweb:test

docker logs nylonweb   # confirm lighttpd started correctly with no errors
```

### 4. Verify the Web UI

Open `http://localhost:18080/` in a browser; you'll see the login page. Log in with the mock
credentials:

- Username: `admin`
- Password: `admin123`

After logging in, you can switch between pages using the left-side menu — Dashboard / Wifi /
Network / Firewall / Devices / System — and toggle light/dark theme from the top-right corner.

### 5. Verify the REST API (curl)

```bash
# Static home page
curl -s -o /dev/null -w "HTTP %{http_code}\n" http://localhost:18080/
# => HTTP 200

# System status (reads from /proc)
curl -s http://localhost:18080/rest/status

# Login (success)
curl -s -X POST http://localhost:18080/rest/user \
  -H "Content-Type: application/json" \
  -d '{"action":"login","username":"admin","password":"admin123"}'
# => {"success":true,"token":"nylonweb-admin-session","username":"admin"}

# Login (wrong password)
curl -s -X POST http://localhost:18080/rest/user \
  -H "Content-Type: application/json" \
  -d '{"action":"login","username":"admin","password":"wrong"}'
# => {"error":"Invalid username or password."}

# Read UCI system config
curl -s http://localhost:18080/rest/system

# PATCH to modify hostname (writes back to /etc/config/system in real time and commits)
curl -s -X PATCH http://localhost:18080/rest/system \
  -H "Content-Type: application/json" \
  -d '{"ref":"@system[0]","hostname":"NylonWeb-Test"}'

# A subsequent GET should show the updated hostname (confirming it was actually written back
# to the config file, not just held in memory as mock data)
curl -s http://localhost:18080/rest/system

# Other resources
curl -s http://localhost:18080/rest/network
curl -s http://localhost:18080/rest/wifi
curl -s http://localhost:18080/rest/firewall
curl -s http://localhost:18080/rest/device

# HTTPS (self-signed certificate, requires -k)
curl -sk -o /dev/null -w "HTTPS %{http_code}\n" https://localhost:18443/
# => HTTPS 200
```

The full end-to-end flow above (static page, successful/failed login, UCI read, PATCH write
followed by a confirming GET, and HTTPS listening) has been verified locally and passes.

### 6. Cleanup

```bash
docker rm -f nylonweb
docker rmi nylonweb:test   # if the image is no longer needed
```

## Integrating into a Production OpenWrt Environment

The current Docker image is a "simulated UCI environment", convenient for developing and
verifying UI and API behavior on a regular Linux/PC machine. To deploy to a **real OpenWrt
router**, the following adjustments are needed:

### 1. Cross-compile instead of building from source inside the container

Production OpenWrt devices are typically embedded platforms such as MIPS/ARM, so you can't
directly use x86_64 binaries built inside the Docker `ubuntu:22.04` image. Recommended
approach:

- Use the OpenWrt SDK (matching your device's target, e.g. `ramips`, `ath79`) to create a
  `package/nylonweb` feed, packaging `packges/cJSON`, `packges/cREST`, and `cgi/` as a standard
  OpenWrt Makefile package (`Package/nylonweb/Build/Compile` invokes the existing `Makefile`),
  and cross-compile via `make package/nylonweb/compile`.
- `libubox` / `libuci` are **already built into** OpenWrt, so there's no need to `git clone`
  and build them yourself as in the Dockerfile — just declare
  `DEPENDS:=+libubox +libuci +libjson-c` in the package's `Makefile` to link against the
  system's existing libraries.

### 2. Remove the simulated UCI files and use the device's real configuration

- **Do not** copy `test/uci-config/*` onto the device's `/etc/config/`; those files are only
  mock data for development.
- OpenWrt devices already come with `/etc/config/system`, `network`, `wireless`, `firewall`,
  and `dhcp`. `UciUtil.c` only calls standard `libuci` APIs (`uci_alloc_context` / `uci_load` /
  `uci_lookup_ptr` / `uci_set` / `uci_commit`), which work the same way against real
  configuration files — no code changes needed.
- `/etc/config/users` is a custom mock credentials file for this project. For production, it's
  recommended to integrate with OpenWrt's existing account mechanism instead (e.g.
  authenticating via `shadow`/`/etc/passwd` or LuCI's `rpcd`/`ubus session`), and change the
  verification logic in `UserController.c` to call that mechanism rather than comparing against
  a plaintext password file directly.

### 3. Web server and FastCGI

- OpenWrt's official package repository already provides `lighttpd` (commonly used by the
  `luci-*` family), so you can simply run
  `opkg install lighttpd lighttpd-mod-fastcgi lighttpd-mod-openssl` instead of compiling from
  source as in the Dockerfile.
- Merge the rules from `cgi/conf/lighttpd.conf` (the `fastcgi.server` pointing to `/rest`, with
  `bin-path` pointing to the cross-compiled `nylonweb_cgi`) into OpenWrt's
  `/etc/lighttpd/conf.d/` (or directly into `/etc/lighttpd/lighttpd.conf`), and check whether
  the paths conflict with other services on the device (e.g. an existing uhttpd/LuCI setup);
  use a different port or a reverse proxy path if necessary.
- If the device uses `uhttpd` (LuCI's default server) instead of `lighttpd`, you can either
  adapt `nylonweb_cgi` to `uhttpd`'s CGI/FastCGI support, or run NylonWeb alongside LuCI on a
  different port.

### 4. SSL certificates

- The Dockerfile generates a "self-signed certificate" at build time for local testing only.
  For production, it's recommended to:
  - Use OpenWrt's existing `uhttpd`/`lighttpd` certificate mechanism, or
  - Let administrators upload their own certificate, or
  - Integrate ACME (e.g. `luci-app-acme`) for automatic certificate issuance.

### 5. Frontend static files

- The `webui/dist` build output can be placed directly under the device's `/www/nylonweb/` (or
  a subpath under the existing `/www`); it's small (pure static HTML/CSS/JS), and a typical
  OpenWrt device's flash storage has plenty of room for it.
- If sharing the same web server with LuCI, remember to adjust the `publicPath` in
  `vue.config.js` and `vue-router`'s base path to avoid routing conflicts.

### 6. Suggested migration steps overview

1. Verify functional correctness on a development machine using this Dockerfile (see the
   Docker Verification Steps section of this README).
2. Set up an OpenWrt SDK environment and package `cgi/` and `packges/` as an OpenWrt package
   (declare `DEPENDS` to link against the device's existing `libubox`/`libuci`/`libjson-c`/
   `libfcgi`).
3. Cross-compile `nylonweb_cgi` for the target architecture, then `opkg install` it or `scp`
   it onto the device for testing.
4. Adjust the `lighttpd`/`uhttpd` configuration to route `/rest` to `nylonweb_cgi`.
5. Remove the simulated `uci-config` and switch to reading/writing the device's real
   `/etc/config/*`; for production, account verification should be integrated with OpenWrt's
   existing mechanism.
6. Deploy the `webui/dist` static files to the device's web root, then verify from a browser
   on the local network.

## Known Limitations

- `test/uci-config/users` is a plaintext credentials file, intended only for local
  simulation. **Do not** reuse this file format or its verification logic in a production
  environment.
- The `nylonweb_cgi` binary compiled inside the Docker image is an x86_64 binary and **cannot**
  be run directly on an OpenWrt device — it must be cross-compiled as described in the section
  above.
- The return-type warning on `main()` (`void main(...)`) is an existing code style choice; it
  doesn't affect functionality, but it's recommended to switch to a standard `int main(...)`
  in the future.
