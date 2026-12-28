FROM alpine:3.20 AS build
RUN apk add --no-cache g++ make
WORKDIR /app
COPY include ./include
COPY src ./src
COPY Makefile ./
RUN make url_shortener

FROM alpine:3.20
RUN apk add --no-cache libstdc++ && adduser -D -H appuser
WORKDIR /app
COPY --from=build /app/url_shortener ./url_shortener
USER appuser
EXPOSE 8080
CMD ["./url_shortener"]
