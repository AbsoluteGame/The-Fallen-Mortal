# Stage 1: compile C++ to WebAssembly
FROM emscripten/emsdk:4.0.10 AS build
WORKDIR /app
COPY . .
RUN mkdir -p /out && em++ src/*.cpp -std=c++17 -O2 -sALLOW_MEMORY_GROWTH=1 -sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE='$UTF8ToString' --shell-file shell.html -o /out/index.html && cp -r assets /out/

# Stage 2: serve the game
FROM nginx:1.27-alpine
RUN sed -i 's/listen  *80;/listen 10000;/' /etc/nginx/conf.d/default.conf
COPY --from=build /out/ /usr/share/nginx/html/
EXPOSE 10000
