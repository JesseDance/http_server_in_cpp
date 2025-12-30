#include <iostream>
#include <cstring>
#include <string>
#include <sstream>

#include <unistd.h>		//close()
#include <sys/socket.h>	//socket, bind, listen, accept
#include <netinet/in.h>	//sockaddr_in

int main() {
	//create socket
	int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if(server_fd < 0) {
		perror("socket");
		return 1;
	}

	//set option to reuse previous bind to tell OS that 
	//the TIME_WAIT can be overridden
	int opt = 1;
	if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
		perror("setsockopt");
		close(server_fd);
		return 1;
	}

	//bind to address
	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(8080);

	if(bind(server_fd, (sockaddr*)&address, sizeof(address)) < 0) {
		perror("bind");
		close(server_fd);
		return 1;
	}

	//listen
	if(listen(server_fd, 1) < 0) {
		perror("listen");
		close(server_fd);
		return 1;
	}

	std::cout << "Server listening on port 8080...\n";

	//accept one connection
	int client_fd = accept(server_fd, nullptr, nullptr);
	if(client_fd < 0) {
		perror("accept");
		close(server_fd);
		return 1;
	}

	//read request
	std::string request;
	char buffer[1024];

	while (true) {
		ssize_t bytesRead = read(client_fd, buffer, sizeof(buffer));
		if(bytesRead <= 0) {
			break;
		}

		request.append(buffer, bytesRead);

		if(request.find("\r\n\r\n") != std::string::npos) {
			break;
		}
	}

	//extract request line
	size_t lineEnd = request.find("\r\n");
	std::string requestLine = request.substr(0, lineEnd);

	std::cout << "Request line: " << requestLine << "\n";

	std::cout << "---- RAW REQUEST ----\n";
	std::cout << buffer;
	std::cout << "\n---------------------\n";

	//parse method, path, version from request line
	std::istringstream iss(requestLine);
	std::string method, path, version;
	iss >> method >> path >> version;

	//add routing logic
	int statusCode = 200;
	std::string body;

	if(method != "GET") {
		statusCode = 405;
		body = "Method Not Allowed\n";
	} else if (path == "/") {
		body = "Welcome to the C++ http server\n";
	} else if (path == "/health") {
		body = "OK\n";
	} else {
		statusCode = 404;
		body = "Not found\n";
	}

	//build http response
	std::string statusText = 
		(statusCode == 200) ? "OK" :
		(statusCode == 404) ? "Not Found" :
		(statusCode == 405) ? "Method Not Allowed" :
		"Error";

	std::string response = 
		"HTTP/1.1 " + std::to_string(statusCode) + " " + statusText + "r\n"
		"Content-Type: text/plain\r\n"
		"Content-Length: " + std::to_string(body.size()) + "\r\n"
		"Connection: close\r\n"
		"\r\n" + 
		body;


	write(client_fd, response.c_str(), response.size());

	//cleanup
	close(client_fd);
	close(server_fd);

	return 0;
}