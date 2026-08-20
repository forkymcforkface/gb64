FROM ubuntu:22.04@sha256:2edbbc5dc405e9612ba3584ce95480277e3eb374407b5505fe26f17df77c7dbc

ARG DEBIAN_FRONTEND=noninteractive

ENV N64_LIBGCCDIR=/opt/crashsdk/lib/gcc/mips64-elf/12.2.0
ENV ROOT=/etc/n64
ENV RSP2DWARF=/usr/local/bin/rsp2dwarf
ENV PATH=/opt/crashsdk/bin:/etc/n64/usr/sbin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

RUN dpkg --add-architecture i386 && \
    apt-get update && \
    apt-get install -y --no-install-recommends \
        bison build-essential ca-certificates cmake flex git golang-go \
        libpng-dev pkg-config && \
    echo "deb [trusted=yes] https://crashoveride95.github.io/apt ./" \
        > /etc/apt/sources.list.d/n64sdk.list && \
    apt-get update && \
    apt-get install -y --no-install-recommends \
        binutils-mips-n64=2.39-3-1 gcc-mips-n64=12.2.0-3-1 \
        libnaudio=2.0.L-8 libnustd=1.3.3-8 libnusys=2.0.7-10 \
        makemask=0.2.1-c0f4ffc n64sdk=2.0.L-24 \
        root-compatibility-environment=1.0.8 rsp-tools=2.4.4 && \
    rm -rf /var/lib/apt/lists/*

RUN git clone --branch v0.5.2 --depth 1 \
        https://github.com/gbdev/rgbds.git /tmp/rgbds && \
    make -C /tmp/rgbds -j"$(nproc)" && \
    make -C /tmp/rgbds install && \
    rm -rf /tmp/rgbds

RUN mkdir -p /root/go/src/github.com/lambertjamesd && \
    git clone https://github.com/lambertjamesd/rsp2dwarf.git \
        /root/go/src/github.com/lambertjamesd/rsp2dwarf && \
    git -C /root/go/src/github.com/lambertjamesd/rsp2dwarf checkout \
        b11c7306163f3775f63e941b33d58cb992b072ca && \
    cd /root/go/src/github.com/lambertjamesd/rsp2dwarf && \
    GO111MODULE=off go build -o /usr/local/bin/rsp2dwarf . && \
    rm -rf /root/go/src/github.com/lambertjamesd/rsp2dwarf

WORKDIR /workspace

CMD ["make", "-j2", "FINAL=YES", "USE_PLACEHOLDER=1"]
