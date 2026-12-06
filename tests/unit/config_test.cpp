#include <gtest/gtest.h>

#include <moji/config.h>

#include <chrono>

namespace {

TEST(ConfigTest, UsesExpectedDefaults) {
    const moji::Config config;
    EXPECT_EQ(config.port, 8080);
    EXPECT_EQ(config.threads, 1);
    EXPECT_EQ(config.max_body_size, 10u * 1024u * 1024u);
    EXPECT_EQ(config.timeout_seconds, std::chrono::seconds{30});
    EXPECT_EQ(config.shutdown_timeout, std::chrono::seconds{30});
    EXPECT_EQ(config.server_name, "mojito/0.1.0");
    EXPECT_FALSE(config.expose_client_ip);
    EXPECT_EQ(config.execution_model, moji::ExecutionModel::PerWorker);
    EXPECT_EQ(config.protocol, moji::NetworkProtocol::HTTP);
    EXPECT_TRUE(config.certificate_chain_file.empty());
    EXPECT_TRUE(config.private_key_file.empty());
}

TEST(ConfigTest, BuilderPopulatesAllFields) {
    const moji::Config config = moji::ConfigBuilder{}
        .port(9090)
        .threads(4)
        .max_body_size(4096)
        .timeout(std::chrono::seconds{15})
        .shutdown(std::chrono::seconds{5})
        .server_name("custom/1.0")
        .expose_client_ip(true)
        .execution_model(moji::ExecutionModel::SharedContext)
        .protocol(moji::NetworkProtocol::HTTPS)
        .certificate_chain_file("cert.pem")
        .private_key_file("key.pem")
        .build();

    EXPECT_EQ(config.port, 9090);
    EXPECT_EQ(config.threads, 4);
    EXPECT_EQ(config.max_body_size, 4096u);
    EXPECT_EQ(config.timeout_seconds, std::chrono::seconds{15});
    EXPECT_EQ(config.shutdown_timeout, std::chrono::seconds{5});
    EXPECT_EQ(config.server_name, "custom/1.0");
    EXPECT_TRUE(config.expose_client_ip);
    EXPECT_EQ(config.execution_model, moji::ExecutionModel::SharedContext);
    EXPECT_EQ(config.protocol, moji::NetworkProtocol::HTTPS);
    EXPECT_EQ(config.certificate_chain_file, "cert.pem");
    EXPECT_EQ(config.private_key_file, "key.pem");
}

} // namespace
