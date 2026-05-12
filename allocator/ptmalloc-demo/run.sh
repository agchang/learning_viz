#!/bin/sh
# Run both demos inside a Debian-glibc container.
set -e
cd "$(dirname "$0")"

docker run --rm -v "$PWD":/work -w /work debian:12-slim sh -c '
  set -e
  export DEBIAN_FRONTEND=noninteractive
  apt-get update -qq >/dev/null
  apt-get install -qq -y gcc \
    libmimalloc2.0 \
    libjemalloc2 \
    libtcmalloc-minimal4 >/dev/null
  gcc -O2 -o demo1 demo1_rss.c
  gcc -O2 -o demo2 demo2_tail.c

  MIMALLOC=$(ldconfig -p | grep -m1 libmimalloc.so | awk "{print \$NF}")
  JEMALLOC=$(ldconfig -p | grep -m1 libjemalloc.so | awk "{print \$NF}")
  TCMALLOC=$(ldconfig -p | grep -m1 libtcmalloc_minimal.so | awk "{print \$NF}")
  echo "Allocators found:"
  echo "  mimalloc:  $MIMALLOC"
  echo "  jemalloc:  $JEMALLOC"
  echo "  tcmalloc:  $TCMALLOC"

  echo
  echo "================================================================"
  echo "DEMO 1: fragmentation pins RSS (glibc only — uses malloc_trim)"
  echo "================================================================"
  ./demo1

  echo
  echo "================================================================"
  echo "DEMO 2: tail latency across allocators"
  echo "================================================================"
  ALLOCATOR_NAME="glibc ptmalloc2"   ./demo2
  ALLOCATOR_NAME="mimalloc"          LD_PRELOAD=$MIMALLOC ./demo2
  ALLOCATOR_NAME="jemalloc"          LD_PRELOAD=$JEMALLOC ./demo2
  ALLOCATOR_NAME="tcmalloc-minimal"  LD_PRELOAD=$TCMALLOC ./demo2
'
