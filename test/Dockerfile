# syntax=docker/dockerfile:1
#
# NylonWeb deployment image.
#
# Build steps roughly mirror https://github.com/JeffTsengTwn/lighttpd-docker
# (compile lighttpd + FastCGI from source, drop in conf/ssl/webroot), with
# extra stages to build the Vue3 UI and OpenWrt's libubox/uci so the cgi
# app can read/write real UCI config files.
#
#   docker build -f test/Dockerfile -t nylonweb .   (run from the repo root)
#   docker run -d -p 8080:8080 -p 8443:443 nylonweb
#   open http://localhost:8080  (admin / admin123)
#
# Or simply: make docker-run

# ---------------------------------------------------------------------------
# Stage 1: build the Vue3 web UI
# ---------------------------------------------------------------------------
FROM node:20 AS webui-builder

WORKDIR /webui
COPY webui/package.json webui/package-lock.json* ./
RUN npm ci
COPY webui/ ./
RUN npm run build

# ---------------------------------------------------------------------------
# Stage 2: runtime image - lighttpd + FastCGI + libuci + NylonWeb cgi app
# ---------------------------------------------------------------------------
FROM ubuntu:22.04 AS runtime
LABEL maintainer="NylonWeb"
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
  && apt-get install -y --no-install-recommends \
       git autoconf automake libtool m4 pkg-config \
       libpcre2-dev zlib1g-dev libssl-dev build-essential wget libbz2-dev \
       cmake ca-certificates openssl libjson-c-dev \
  && rm -rf /var/lib/apt/lists/*

WORKDIR /usr/src

# --- lighttpd (built from source, matches lighttpd-docker) ---------------
RUN wget -q https://download.lighttpd.net/lighttpd/releases-1.4.x/lighttpd-1.4.76.tar.gz \
  && tar -xzf lighttpd-1.4.76.tar.gz \
  && cd lighttpd-1.4.76 \
  && ./autogen.sh \
  && ./configure -C --prefix=/usr/local --with-openssl --without-pcre \
  && make -j"$(nproc)" \
  && make install \
  && cd /usr/src && rm -rf lighttpd-1.4.76 lighttpd-1.4.76.tar.gz \
  && mkdir -p /etc/lighttpd/ssl /var/www/public /var/log/lighttpd

# --- FastCGI runtime library (used by cREST) ------------------------------
RUN git clone --depth 1 https://github.com/FastCGI-Archives/fcgi2.git \
  && cd fcgi2 \
  && ./autogen.sh \
  && ./configure \
  && make -j"$(nproc)" \
  && make install \
  && cd /usr/src && rm -rf fcgi2 \
  && ldconfig

# --- libubox (OpenWrt uci dependency) -------------------------------------
RUN git clone --depth 1 https://github.com/openwrt/libubox.git \
  && cmake -B libubox/build -S libubox -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_LUA=OFF -DBUILD_EXAMPLES=OFF \
  && cmake --build libubox/build -j"$(nproc)" \
  && cmake --install libubox/build \
  && rm -rf libubox \
  && ldconfig

# --- uci (OpenWrt Unified Configuration Interface) ------------------------
RUN git clone --depth 1 https://github.com/openwrt/uci.git \
  && cmake -B uci/build -S uci -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_LUA=OFF \
  && cmake --build uci/build -j"$(nproc)" \
  && cmake --install uci/build \
  && rm -rf uci \
  && ldconfig

# --- NylonWeb: cJSON + cREST + cgi app ------------------------------------
WORKDIR /usr/src/NylonWeb
COPY Makefile ./Makefile
COPY packges/cJSON ./packges/cJSON
COPY packges/cREST/cREST.c packges/cREST/cREST.h packges/cREST/Makefile ./packges/cREST/
COPY cgi ./cgi

RUN make all \
  && make install \
  && ldconfig \
  && cd /usr/src && rm -rf /usr/src/NylonWeb

# --- mock UCI config (acts as the router's /etc/config) ------------------
RUN mkdir -p /etc/config
COPY test/uci-config/ /etc/config/

# --- web UI static build ---------------------------------------------------
COPY --from=webui-builder /webui/dist/ /var/www/public/

# --- self-signed TLS certificate (generated at build time, not committed) -
RUN openssl req -x509 -nodes -newkey rsa:2048 -days 825 \
      -subj "/CN=nylonweb.local" \
      -keyout /tmp/nylonweb.key -out /tmp/nylonweb.crt \
  && cat /tmp/nylonweb.crt /tmp/nylonweb.key > /etc/lighttpd/ssl/server.pem \
  && rm -f /tmp/nylonweb.key /tmp/nylonweb.crt \
  && chmod 600 /etc/lighttpd/ssl/server.pem

COPY cgi/conf/lighttpd.conf /etc/lighttpd/lighttpd.conf

EXPOSE 8080 443

CMD ["/usr/local/sbin/lighttpd", "-D", "-f", "/etc/lighttpd/lighttpd.conf"]
