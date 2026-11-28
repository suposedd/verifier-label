#include "aredl.hpp"
#include "Geode/utils/web.hpp"

using namespace geode::prelude;

void fetch(TaskHolder<web::WebResponse> &holder, const std::string &id, bool isTwoPlayer,
           bool isPlatformer,
           const std::function<void(VerificationResult)> &onResult) {
    std::string url{
        fmt::format("https://api.aredl.net/v2/api/{}/levels/{}",
                    isPlatformer ? "arepl" : "aredl",
                    isTwoPlayer ? id + "_2p" : id)
    };

    auto webReq = web::WebRequest();

    holder.spawn(
        webReq.get(url), [onResult, isTwoPlayer](const web::WebResponse &res) {
            VerificationResult result{};
            int status{res.code()};

            switch (status) {
                case 200: {
                    auto data{res.json()};
                    if (!data) {
                        log::warn("could not parse aredl response");
                        result.status = FetchStatus::error;
                        break;
                    }

                    const auto &parsed = data.unwrap();

                    if (auto verifications = parsed["verifications"].asArray()) {
                        auto &list{verifications.unwrap()};

                        if (isTwoPlayer) {
                            for (const auto &verification: list) {
                                result.verifiers.push_back(
                                    verification["submitted_by"]["global_name"].asString().unwrapOr("-"));
                            }

                            if (!list.empty()) {
                                result.videoURL = list[0]["video_url"].asString().unwrapOr("");
                            }
                        } else if (!list.empty()) {
                            result.verifiers.push_back(
                                    list.back()["submitted_by"]["global_name"].asString().unwrapOr("-"));
                            result.videoURL = list.back()["video_url"].asString().unwrapOr("");
                        }
                    }

                    if (!result.verifiers.empty()) {
                        result.status = FetchStatus::ok;
                    }
                    break;
                }
                case 404: {
                    result.status = FetchStatus::notFound;
                    break;
                }
                case 429: {
                    result.status = FetchStatus::rateLimited;
                    break;
                }
                default:
                    log::warn("unexpected serverside issue occurred ({})", status);
                    break;
            }

            onResult(result);
        });
}
