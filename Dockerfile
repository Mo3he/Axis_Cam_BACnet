# Build both architectures from this single Dockerfile:
#   docker build --build-arg ARCH=aarch64 --target package -t bacnet_server-aarch64 .
#   docker build --build-arg ARCH=armv7hf --target package -t bacnet_server-armv7hf .
#
# Prefer ./build.sh, which does both and collects the .eap files in ./releases.
ARG ARCH=aarch64
ARG SDK_VERSION=12.10.0
ARG UBUNTU_VERSION=24.04
ARG SDK_REPO=axisecp
ARG SDK=acap-native-sdk

FROM $SDK_REPO/$SDK:$SDK_VERSION-$ARCH-ubuntu$UBUNTU_VERSION AS package
ARG ARCH

# bacnet-stack is built as a static BACnet/IP library: not a BBMD, but it can
# register with one as a foreign device (BBMD=client, see docs/PICS.md). Its Makefile hardcodes gcc, so pass the SDK toolchain.
# patches/bacnet-stack-link-local.patch: an interface whose first IPv4
# address is link-local (zeroconf next to DHCP, as on an AXIS P7304) put
# BACnet/IP on 169.254.x.x, unreachable from the LAN; use the routable one.
# renovate: datasource=github-tags depName=bacnet-stack/bacnet-stack extractVersion=^bacnet-stack-(?<version>.+)$
ARG BACNET_STACK_VERSION=1.8.0
ARG BACNET_STACK_SHA256=3c80abf1a7ca8edc787335353c974fae2245dab46628113f4b65600738648577
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
COPY patches /tmp/patches
RUN mkdir -p /opt/bacnet-stack && \
    curl -fsSL -o /tmp/bacnet-stack.tar.gz \
        "https://github.com/bacnet-stack/bacnet-stack/archive/refs/tags/bacnet-stack-$BACNET_STACK_VERSION.tar.gz" && \
    echo "$BACNET_STACK_SHA256  /tmp/bacnet-stack.tar.gz" | sha256sum -c - && \
    tar -xzf /tmp/bacnet-stack.tar.gz --strip-components=1 -C /opt/bacnet-stack && \
    rm /tmp/bacnet-stack.tar.gz && \
    patch -d /opt/bacnet-stack -p1 </tmp/patches/bacnet-stack-link-local.patch && \
    . /opt/axis/acapsdk/environment-setup* && \
    make -s -C /opt/bacnet-stack/apps lib BACDL=bip BBMD=client BACNET_PORT=linux CC="$CC" AR="$AR" >/dev/null

# Vendor identifier and name reported by the Device object (docs/PICS.md).
ARG BACNET_VENDOR_ID=260
ARG BACNET_VENDOR_NAME='BACnet Stack at SourceForge'
RUN case "$BACNET_VENDOR_ID" in ''|*[!0-9]*) echo 'BACNET_VENDOR_ID must be a number' >&2; exit 1 ;; esac && \
    [ "$BACNET_VENDOR_ID" -le 65535 ] || { echo 'BACNET_VENDOR_ID must be 0 to 65535' >&2; exit 1; }

COPY app /opt/app/
COPY LICENSE /opt/app/LICENSE
WORKDIR /opt/app
# AXIS OS sends no caching rules with the .js and .css files, so after an update a
# browser could go on using those of the version before. The pages therefore ask
# for them with a fingerprint of the page files behind the name.
RUN v=$(find /opt/app/html -type f | LC_ALL=C sort | xargs cat | md5sum | cut -c1-8) && \
    find /opt/app/html -name '*.html' -exec sed -i -E "s/((href|src)=\"[^\":?#]+\.(js|css))\"/\1?v=$v\"/g" {} + && \
    grep -rqF "?v=$v" /opt/app/html

RUN sed -i "s/\"BUILDARCH\"/\"$ARCH\"/" manifest.json && \
    find . -name .DS_Store -delete && \
    # The camera shows only the package's LICENSE, so the third-party
    # licenses go into it, after the app's own license.
    { printf '\n\n==== Third-party software in this package ====\n\n'; \
      cat THIRD_PARTY_LICENSES.txt; } >> LICENSE && rm THIRD_PARTY_LICENSES.txt && \
    . /opt/axis/acapsdk/environment-setup* && \
    BACNET_VENDOR_ID="$BACNET_VENDOR_ID" BACNET_VENDOR_NAME="$BACNET_VENDOR_NAME" \
        acap-build ./

FROM scratch
COPY --from=package /opt/app/*.eap /
