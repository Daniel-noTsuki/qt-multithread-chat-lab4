TEMPLATE = subdirs
CONFIG += ordered

SUBDIRS += server client

server.file = server/ChatServer.pro
client.file = client/ChatClient.pro

