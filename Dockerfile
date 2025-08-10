FROM ubuntu:20.04 

RUN apt-get update
RUN DEBIAN_FRONTEND=noninteractive apt-get install -qq \
  build-essential \
  valgrind \
  telnet \
  netcat \
  net-tools

WORKDIR /aether

# COPY Makefile ./
# COPY src ./
# RUN make 

EXPOSE 3000
