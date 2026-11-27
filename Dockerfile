# syntax=docker/dockerfile:1

FROM gcc:13-bookworm AS build
WORKDIR /src
COPY . .
RUN make && make test

FROM debian:bookworm-slim
RUN useradd --system --uid 10001 --no-create-home cipher-cerberus
COPY --from=build /src/bin/cipher-cerberus /usr/local/bin/cipher-cerberus
USER 10001
ENTRYPOINT ["/usr/local/bin/cipher-cerberus"]
CMD ["help"]
