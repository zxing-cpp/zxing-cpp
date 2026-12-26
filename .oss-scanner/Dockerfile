FROM debian:bookworm

ENV DEBIAN_FRONTEND=noninteractive \
    CC=clang \
    CXX=clang++

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates build-essential clang cmake ninja-build git \
    && rm -rf /var/lib/apt/lists/*

COPY . /src
WORKDIR /src

RUN cmake -S /src -B /src/build -G Ninja \
        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCMAKE_C_FLAGS="-g -fno-omit-frame-pointer" \
        -DCMAKE_CXX_FLAGS="-g -fno-omit-frame-pointer" \
        -DZXING_READERS=ON \
        -DZXING_WRITERS=BOTH \
        -DZXING_C_API=ON \
        -DZXING_EXAMPLES=OFF \
        -DZXING_UNIT_TESTS=ON \
        -DZXING_DEPENDENCIES=GITHUB \
    && cmake --build /src/build --parallel "$(nproc)"

RUN ctest --test-dir /src/build --output-on-failure \
        --parallel "$(nproc)" --timeout 300 \
    || echo "WARNING: ctest reported failures"