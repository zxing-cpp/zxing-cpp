FROM debian:trixie

ENV DEBIAN_FRONTEND=noninteractive \
    CC=clang \
    CXX=clang++

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates build-essential clang cmake ninja-build git nano\
    && rm -rf /var/lib/apt/lists/*

COPY . /src
WORKDIR /src

RUN git submodule update --init --recursive \
    && cmake -S /src -B /src/build -G Ninja \
        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCMAKE_C_FLAGS="-g -fno-omit-frame-pointer" \
        -DCMAKE_CXX_FLAGS="-g -fno-omit-frame-pointer" \
        -DZXING_READERS=ON \
        -DZXING_WRITERS=BOTH \
        -DZXING_C_API=ON \
        -DZXING_EXAMPLES=ON \
        -DZXING_EXAMPLES_USE_WEBP=ON \
        -DZXING_BLACKBOX_TESTS=ON \
        -DZXING_UNIT_TESTS=ON \
        -DZXING_DEPENDENCIES=GITHUB \
    && cmake --build /src/build --parallel "$(nproc)"

RUN ctest --test-dir /src/build --output-on-failure \
        --parallel "$(nproc)" --timeout 300 \
    || echo "WARNING: ctest reported failures"