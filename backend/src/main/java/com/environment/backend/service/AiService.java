package com.environment.backend.service;

import lombok.extern.slf4j.Slf4j;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.http.HttpEntity;
import org.springframework.http.HttpHeaders;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Service;
import org.springframework.web.client.RestTemplate;

import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

@Service
@Slf4j
public class AiService {

    @Value("${ai.api.url}")
    private String apiUrl;

    @Value("${ai.api.api-key}")
    private String apiKey;

    @Value("${ai.api.model:qwen-plus}")
    private String model;

    private final RestTemplate restTemplate = new RestTemplate();

    public String callAi(String prompt) {
        HttpHeaders headers = new HttpHeaders();
        headers.setContentType(MediaType.APPLICATION_JSON);
        headers.setBearerAuth(apiKey);

        Map<String, Object> messages = new HashMap<>();
        messages.put("role", "user");
        messages.put("content", prompt);

        Map<String, Object> body = new HashMap<>();
        body.put("model", model);
        body.put("messages", Collections.singletonList(messages));
        body.put("stream", false);

        HttpEntity<Map<String, Object>> entity = new HttpEntity<>(body, headers);

        try {
            ResponseEntity<Map<String, Object>> response = restTemplate.postForEntity(apiUrl, entity, (Class<Map<String, Object>>) (Class<?>) Map.class);
            if (response.getStatusCode().is2xxSuccessful()) {
                Map<String, Object> result = response.getBody();
                if (result == null) {
                    return "无法获取AI建议";
                }
                List<?> choices = (List<?>) result.get("choices");
                if (choices != null && !choices.isEmpty()) {
                    Map<String, Object> first = (Map<String, Object>) choices.get(0);
                    Map<String, Object> message = (Map<String, Object>) first.get("message");
                    return message == null ? "无法获取AI建议" : (String) message.get("content");
                }
            }
        } catch (Exception e) {
            log.error("调用AI API失败", e);
        }
        return "无法获取AI建议";
    }
}