FROM alpine:3.20

# Toolchain + tools:
# - clang / clang++ for compilation
# - clang-extra-tools for clang-tidy / clang-format
# - cmake + ninja for build
# - git for diff/show
RUN apk add --no-cache \
    bash \
    build-base \
    clang \
    clang-extra-tools \
    cmake \
    git \
    ninja

ENV CC=clang
ENV CXX=clang++

WORKDIR /workspaces/code_writer

