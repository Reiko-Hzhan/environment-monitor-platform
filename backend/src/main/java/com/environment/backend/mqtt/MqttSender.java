package com.environment.backend.mqtt;

import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Component;

@Component
public class MqttSender {
    @Autowired
    private MqttGateway mqttGateway;

    public void send(String topic, String payload) {
        mqttGateway.sendToMqtt(topic, payload);
    }

    public void send(String topic, int qos, String payload) {
        mqttGateway.sendToMqtt(topic, qos, payload);
    }
}