#include <masap/api/APIServer.hpp>


namespace masap::api::apiserver {
    APIServer::APIServer(Config& cfg)
		: log(Logger::getInstance(cfg.logPath, cfg.logCount)), config(cfg)
    {
    }

	APIServer::~APIServer()
	{

	}

    void APIServer::run()
    {
        crow::SimpleApp app;

        registerRoutes(app);

        log.Info("MASAP API started on 127.0.0.1:" + config.apiPort);
        if (config.multithreaded) {
            app.bindaddr("127.0.0.1")
                .port(config.apiPort)
                .multithreaded()
                .run();
        }
        else {
            app.bindaddr("127.0.0.1")
                .port(config.apiPort)
                .run();
        }
    }

    void APIServer::registerRoutes(crow::SimpleApp& app)
    {
        // ===================== STATUS =====================
        CROW_ROUTE(app, "/status")
            ([]()
                {
                    crow::json::wvalue res;
                    res["status"] = "ok";
                    res["service"] = "MASAP.API";
                    return res;
                });

        // ===================== PREDICT =====================
        CROW_ROUTE(app, "/predict").methods(crow::HTTPMethod::Post)
            ([](const crow::request& req)
                {
                    auto json = crow::json::load(req.body);

                    if (!json)
                    {
                        return crow::response(400, "Invalid JSON");
                    }

                    std::vector<double> features;

                    for (auto& v : json["features"])
                        features.push_back(v.d());

                    /*analysis::MLMController controller;
                    int prediction = controller.predict(features);*/

                    crow::json::wvalue res;
                    res["prediction"] = "TEST predict";

                    return crow::response(res);
                });

        // ===================== ANALYZE =====================
        CROW_ROUTE(app, "/analyze").methods(crow::HTTPMethod::Post)
            ([](const crow::request& req)
                {
                    auto json = crow::json::load(req.body);

                    if (!json)
                        return crow::response(400);

                    std::vector<double> features;

                    for (auto& v : json["features"])
                        features.push_back(v.d());

                    /*analysis::MLMController controller;
                    auto result = controller.analyze(features);*/

                    crow::json::wvalue res;
                    res["result"] = "TEST analysis";

                    return crow::response(res);
                });

        // ===================== FEATURES =====================
        CROW_ROUTE(app, "/features")
            ([]()
                {
                    crow::json::wvalue res;

                    res["count"] = 0; // сюда потом подключишь feature pipeline
                    res["status"] = "not implemented yet";

                    return res;
                });
    }
}
