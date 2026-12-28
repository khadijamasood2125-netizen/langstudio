FROM gcc:13

RUN apt-get update && apt-get install -y curl \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY server.c ./
COPY compiler/ ./compiler/
COPY frontend/ ./public/

RUN gcc -O2 compiler/engine.c -o engine
RUN gcc -O2 -pthread server.c -o server

EXPOSE 3000

CMD ["./server"]