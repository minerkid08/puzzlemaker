FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt install make gcc g++ libzip4-dev libglfw3-dev libgl-dev -y && rm -rf /var/lib/apt/lists/*

WORKDIR /app

CMD ["/bin/bash"]
