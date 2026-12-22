# Builds the program and packs it with the libraries it needs at run time.
# It needs a webcam and a display, so running it works on Linux with X11 (see README).
FROM ubuntu:24.04 AS build
RUN apt-get update \
 && apt-get install -y --no-install-recommends g++ make pkg-config libopencv-dev libopencv-contrib-dev libsfml-dev nlohmann-json3-dev
WORKDIR /src
COPY makefile ./
COPY include ./include
COPY src ./src
RUN make -j"$(nproc)"

FROM ubuntu:24.04
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      libopencv-core406t64 libopencv-imgproc406t64 libopencv-imgcodecs406t64 libopencv-videoio406t64 \
      libopencv-highgui406t64 libopencv-video406t64 libopencv-contrib406t64 \
      libsfml-graphics2.6 libsfml-window2.6 libsfml-system2.6 libsfml-audio2.6 \
 && rm -rf /var/lib/apt/lists/*
# The program loads assets/, font/ and rsrc/ and writes data/output/ relative to the working directory.
RUN useradd --create-home --groups video,audio player
WORKDIR /app
COPY --from=build /src/startmenu ./
COPY assets ./assets
COPY font ./font
COPY rsrc ./rsrc
RUN mkdir -p data/output/video && chown -R player:player data
USER player
CMD ["./startmenu"]
