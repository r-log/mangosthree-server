# syntax=docker/dockerfile:1
# MaNGOS Three -- one build, two images and the Linux download.
#
#   docker build -f extra/docker/Dockerfile --target mangosd -t mangosthree-mangosd .
#   docker build -f extra/docker/Dockerfile --target realmd  -t mangosthree-realmd  .
#   docker build -f extra/docker/Dockerfile --target package --output pkg .
#
# Everything is compiled once in the `build` stage, for the processor the build runs on
# (x86-64 or 64-bit ARM); each target copies what it needs. The `build-deps` stage is the
# toolchain alone, so CI caches it apart from the compile.
#
# The compile runs on AlmaLinux 8 for its old glibc (2.28): what is linked there starts on
# every distribution with that glibc or a newer one. The compiler is not old: gcc-toolset
# links the newer parts of its C++ library into the binary.

FROM almalinux:8 AS build-deps
SHELL ["/bin/bash", "-c"]
RUN dnf -y install dnf-plugins-core \
    && dnf config-manager --set-enabled powertools \
    && dnf -y module enable mysql:8.0 \
    && dnf -y install --setopt=install_weak_deps=False \
        gcc-toolset-13-gcc-c++ gcc-toolset-13-binutils cmake ninja-build \
        bzip2-devel mysql-devel zlib-devel \
    && dnf clean all

FROM build-deps AS build
# The release this build is for, such as 0.24.3, and its commit; empty for any other build.
ARG RELEASE_VERSION=
ARG REVISION=
ARG REVISION_DATE=
WORKDIR /src
COPY . .
# No tests here: CI's own jobs prove that this source tree compiles and passes.
# WITHOUT_GIT because .dockerignore excludes .git. The rpath is the old kind (DT_RPATH), which
# also serves the libraries that a bundled library needs.
RUN source /opt/rh/gcc-toolset-13/enable \
    && cmake -S . -B build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DRELEASE_DEBUG_INFO=OFF \
        -DCMAKE_INSTALL_PREFIX=/mangos -DCONF_INSTALL_DIR=. \
        -DCMAKE_INSTALL_RPATH='$ORIGIN/lib:$ORIGIN/../lib' \
        -DCMAKE_EXE_LINKER_FLAGS='-Wl,--disable-new-dtags' \
        -DWITHOUT_GIT=1 -DMANGOS_REVISION="$REVISION" -DMANGOS_REVISION_DATE="$REVISION_DATE" \
        -DBUILD_MANGOSD=1 -DBUILD_REALMD=1 -DBUILD_TOOLS=1 \
        -DSCRIPT_LIB_SD3=1 -DPCH=1 \
        -DMANGOS_VERSION_PATCH="$(v=${RELEASE_VERSION##*.}; echo "${v:-0}")" \
    && cmake --build build --parallel \
    && cmake --install build \
    && for bin in /mangos/bin/mangosd /mangos/bin/realmd; do \
           if readelf -d "$bin" | grep -E 'NEEDED.*lib(ssl|crypto)'; then \
               echo "$bin links the removed crypto library" >&2; exit 1; \
           fi; \
           if nm --defined-only "$bin" | grep -E ' (CRYPTO_malloc|EVP_MD_CTX_new|BN_new|ERR_get_error)$'; then \
               echo "$bin carries a static copy of the removed crypto library" >&2; exit 1; \
           fi; \
       done \
    && bash extra/docker/bundle-linux.sh /mangos

# The download: the servers, the tools and the libraries they need, in one flat folder.
FROM scratch AS package
COPY --from=build /mangos /

FROM ubuntu:22.04 AS runtime-base
ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates tzdata gosu \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd -g 1000 mangos \
    && useradd -u 1000 -g mangos -d /mangos -s /usr/sbin/nologin mangos \
    && mkdir -p /mangos/bin /mangos/etc /mangos/data /mangos/logs /mangos/dist \
    && chown -R mangos:mangos /mangos
ENV TZ=Etc/UTC \
    MANGOS_DATA_DIR=/mangos/data \
    MANGOS_LOGS_DIR=/mangos/logs
COPY --chmod=755 extra/docker/docker-entrypoint.sh /usr/local/bin/docker-entrypoint.sh
COPY --from=build /mangos/lib /mangos/bin/lib
VOLUME ["/mangos/etc", "/mangos/data", "/mangos/logs"]
WORKDIR /mangos/bin
ENTRYPOINT ["docker-entrypoint.sh"]

FROM runtime-base AS mangosd
COPY --from=build --chown=mangos:mangos /mangos/mangosd /mangos/bin/
COPY --from=build /mangos/mangosd.conf.dist /mangos/ahbot.conf.dist /mangos/dist/
RUN if ldd /mangos/bin/mangosd | grep 'not found'; then echo 'mangosd: unresolved shared libraries' >&2; exit 1; fi
EXPOSE 8085
CMD ["mangosd"]

FROM runtime-base AS realmd
COPY --from=build --chown=mangos:mangos /mangos/realmd /mangos/bin/
COPY --from=build /mangos/realmd.conf.dist /mangos/dist/
RUN if ldd /mangos/bin/realmd | grep 'not found'; then echo 'realmd: unresolved shared libraries' >&2; exit 1; fi
EXPOSE 3724
CMD ["realmd"]
