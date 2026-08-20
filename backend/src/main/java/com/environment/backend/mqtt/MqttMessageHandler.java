package com.environment.backend.mqtt;

import com.environment.backend.service.CommandService;
import com.environment.backend.service.DeviceService;
import com.environment.backend.service.EnvironmentDataService;
import lombok.extern.slf4j.Slf4j;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.messaging.Message;
import org.springframework.messaging.MessageHandler;
import org.springframework.messaging.MessageHeaders;
import org.springframework.messaging.MessagingException;
import org.springframework.stereotype.Component;

import java.nio.charset.StandardCharsets;

@Component
@Slf4j
public class MqttMessageHandler implements MessageHandler {

    @Autowired
    private DeviceService deviceService;

    @Autowired
    private EnvironmentDataService environmentDataService;

    @Autowired
    private CommandService commandService;

    @Override
    public void handleMessage(Message<?> message) throws MessagingException {
        MessageHeaders headers = message.getHeaders();
        String topic = (String) headers.get("mqtt_receivedTopic");
        Object rawPayload = message.getPayload();
        String payload = rawPayload instanceof byte[]
                ? new String((byte[]) rawPayload, StandardCharsets.UTF_8)
                : String.valueOf(rawPayload);
        log.info("Received message on topic: {}, payload: {}", topic, payload);

        try {
            String deviceId = extractDeviceId(topic);
            if (deviceId == null) {
                log.warn("Invalid topic format: {}", topic);
                return;
            }

            if (topic.endsWith("/register")) {
                deviceService.handleRegister(deviceId, payload);
            } else if (topic.endsWith("/data")) {
                environmentDataService.saveData(deviceId, payload);
            } else if (topic.endsWith("/status")) {
                deviceService.handleStatus(deviceId, payload);
            } else if (topic.endsWith("/ack")) {
                commandService.handleCommandAck(deviceId, payload);
            } else {
                log.warn("Unhandled topic: {}", topic);
            }
        } catch (Exception e) {
            log.error("Failed to process MQTT message. topic={}, payload={}", topic, payload, e);
        }
    }

    private String extractDeviceId(String topic) {
        String[] parts = topic.split("/");
        if (parts.length >= 3) {
            return parts[2];
        }
        return null;
    }
}