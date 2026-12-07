FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt install make gcc g++ libzip-dev libglfw3-dev libgl-dev -y && rm -rf /var/lib/apt/lists/*

WORKDIR /data/puzzlemaker

CMD ["/bin/make", "-f", "build.mk", "linux", "build=build/linux"]
