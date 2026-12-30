FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends gcc make libmariadb-dev libmariadb-dev-compat && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY . /app
RUN make mysql
ENTRYPOINT ["./build/college_mysql"]
