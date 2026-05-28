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

    crow::response APIServer::handleUserCourseRequest(const crow::request& req, const _STD function<_STD string(int, int)>& handler){
        auto json = crow::json::load(req.body);

        if (!json)
        {
			log.Debug("Invalid JSON received in user-course request: " + req.body);
            return crow::response(400, "Invalid JSON");
        }

        if (!json.has("UserID") || json["UserID"].t() != crow::json::type::Number)
        {
			log.Debug("Invalid or missing UserID in user-course request: " + req.body);
            return crow::response(400, "Invalid or missing UserID");
        }

        if (!json.has("CourseID") || json["CourseID"].t() != crow::json::type::Number)
        {
			log.Debug("Invalid or missing CourseID in user-course request: " + req.body);
            return crow::response(400, "Invalid or missing CourseID");
        }

        int userId = json["UserID"].i();
        int courseId = json["CourseID"].i();

        auto result = handler(userId, courseId);

        crow::json::wvalue res;
        res["result"] = result;

        return crow::response(res);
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

                    if (!json.has("CourseID") || json["CourseID"].t() != crow::json::type::Number)
                    {
						log.Debug("Invalid or missing CourseID in dataUpdated endpoint: " + req.body);
                        return crow::response(400, "Invalid or missing CourseID");
                    }

                    int courseId = json["CourseID"].i();

                    auto result = analysisService->dataUpdated(courseId);

                    crow::json::wvalue res;
                    res["result"] = static_cast<bool>(result);

                    return crow::response(res);
                });
    }
}
