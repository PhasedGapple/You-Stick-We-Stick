#include <iostream>
#include <httplib.h>

int main()
{
	httplib::Server http;
	
    http.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type, Authorization"}
        });

    http.Options(".*", [](const httplib::Request&, httplib::Response& res) {
        res.status = 204;
        });

    http.set_mount_point("/", "./static");

    std::cout << "Listening to 0.0.0.0:8080";
    http.listen("0.0.0.0", 8080);
}