#include <masap/api/APIServer.hpp>


namespace masap::api::apiserver {
    APIServer::APIServer(Config& cfg)
		: log(Logger::getInstance(cfg)), config(cfg), analysisService(_STD make_unique<AnalysisService>(cfg))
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

    crow::response APIServer::handleUserCourseRequest(const crow::request& req,const _STD function<nlohmann::json(int, int)>& handler){
        const char* userIdStr = req.url_params.get("userId");
        const char* courseIdStr = req.url_params.get("courseId");

        if (!userIdStr || !courseIdStr)
            return crow::response(400, "Missing userId or courseId");

        int userId, courseId;

        try {
            userId = _STD stoi(userIdStr);
            courseId = _STD stoi(courseIdStr);
        }
        catch (...) {
            return crow::response(400, "Invalid userId or courseId");
        }

        auto result = handler(userId, courseId);

        return crow::response(result.dump());
    }

    void APIServer::registerRoutes(crow::SimpleApp& app)
    {
        // ===================== STATUS =====================
        CROW_ROUTE(app, "/status")
            ([this]()
                {
                    crow::json::wvalue res;
                    res["status"] = "ok";
                    res["service"] = "MASAP.API";

                    log.Info("Status check received");

                    return crow::response(res);
                });

        // ===================== GET RECOMMENDATION =====================
        CROW_ROUTE(app, "/getRecommendation")
            .methods(crow::HTTPMethod::GET)
            ([this](const crow::request& req)
                {
					log.Info("Get recommendation request received: " + req.body);
                    return handleUserCourseRequest(
                        req,
                        [this](int userId, int courseId)
                        {
                            return analysisService->getRecommendation(userId, courseId);
                        }
                    );
                });

        // ===================== PREDICT =====================
        CROW_ROUTE(app, "/predict")
            .methods(crow::HTTPMethod::GET)
            ([this](const crow::request& req)
                {
                    return handleUserCourseRequest(
                        req,
                        [this](int userId, int courseId)
                        {
                            return analysisService->predict(userId, courseId);
                        }
                    );
                });

        // ===================== PREDICT WITH TRAJECTORY =====================
        CROW_ROUTE(app, "/predictWithTrajectory")
            .methods(crow::HTTPMethod::GET)
            ([this](const crow::request& req)
                {
                    return handleUserCourseRequest(
                        req,
                        [this](int userId, int courseId)
                        {
                            return analysisService->predictWithTrajectory(userId, courseId);
                        }
                    );
                });

        // ===================== DATA UPDATED =====================
        CROW_ROUTE(app, "/dataUpdated")
            .methods(crow::HTTPMethod::Post)
            ([this](const crow::request& req)
                {
                    auto json = crow::json::load(req.body);

                    if (!json)
                    {
						log.Debug("Invalid JSON received in dataUpdated endpoint: " + req.body);
                        return crow::response(400, "Invalid JSON");
                    }

                    if (!json.has("courseID") || json["courseID"].t() != crow::json::type::Number)
                    {
						log.Debug("Invalid or missing courseID in dataUpdated endpoint: " + req.body);
                        return crow::response(400, "Invalid or missing courseID");
                    }

                    int courseId = json["courseID"].i();

                    auto result = analysisService->dataUpdated(courseId);

                    crow::json::wvalue res;
                    res["result"] = static_cast<bool>(result);

                    return crow::response(res);
                });
    }
}
