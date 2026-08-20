package com.environment.backend.properties;

import lombok.Data;
import org.springframework.boot.context.properties.ConfigurationProperties;
import org.springframework.stereotype.Component;

@Data
@Component
@ConfigurationProperties(prefix = "spring.mqtt")
public class MqttProperties {
    private String username;
    private String password;
    private String url;
    private String subClientId;
    private String pubClientId;
    private String[] subTopics;
}