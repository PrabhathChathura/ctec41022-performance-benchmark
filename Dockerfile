FROM ubuntu:24.04

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
       build-essential binutils time valgrind python3 ca-certificates \
    && rm -rf /var/lib/apt/lists/*

ARG SOURCE_REVISION=unknown
ENV SOURCE_REVISION=${SOURCE_REVISION}

WORKDIR /workspace
COPY . .
RUN make REVISION="$SOURCE_REVISION" clean o0 o1 o2 o3 smoke

CMD ["./build/o3/benchmark", "--help"]
