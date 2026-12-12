all: twmailer-server twmailer-client

twmailer-server: src/server.cpp src/ldapauth.cpp src/ldapauth.h src/blacklist.cpp src/blacklist.h
	g++ -std=c++17 -Wall -pthread -o twmailer-server src/server.cpp src/ldapauth.cpp src/blacklist.cpp -lldap -llber

twmailer-client: src/client.cpp
	g++ -std=c++17 -Wall -o twmailer-client src/client.cpp

clean:
	rm -f twmailer-server twmailer-client

.PHONY: all clean
