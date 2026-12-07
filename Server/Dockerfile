FROM alpine:3.20 AS builder

RUN apk add --no-cache build-base

WORKDIR /src
COPY war_relay_proto.h war_relay_server.c ./
RUN gcc -std=c11 -O2 -Wall -Wextra -Werror -s war_relay_server.c -o /usr/local/bin/warcraft-relay

FROM alpine:3.20

RUN adduser -D -H warcraft
COPY --from=builder /usr/local/bin/warcraft-relay /usr/local/bin/warcraft-relay

USER warcraft
ENV WAR_RELAY_PORT=25566
EXPOSE 25566/udp

ENTRYPOINT ["/usr/local/bin/warcraft-relay"]
