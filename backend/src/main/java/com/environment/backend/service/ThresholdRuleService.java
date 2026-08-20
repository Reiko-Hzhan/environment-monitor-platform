package com.environment.backend.service;

import com.environment.backend.dto.request.ThresholdRuleItemRequest;
import com.environment.backend.dto.response.ThresholdRuleResponse;
import com.environment.backend.entity.EnvironmentData;

import java.util.List;

public interface ThresholdRuleService {
    List<ThresholdRuleResponse> listByDeviceId(String deviceId, Long userId);

    List<ThresholdRuleResponse> replaceRules(String deviceId, List<ThresholdRuleItemRequest> rules, Long userId);

    void evaluateAndTrigger(String deviceId, EnvironmentData data);
}

