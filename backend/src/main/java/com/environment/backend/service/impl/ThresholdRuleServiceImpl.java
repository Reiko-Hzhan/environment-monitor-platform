package com.environment.backend.service.impl;

import com.alibaba.fastjson.JSON;
import com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper;
import com.baomidou.mybatisplus.core.conditions.update.LambdaUpdateWrapper;
import com.environment.backend.constant.Constants;
import com.environment.backend.dto.request.SendCommandRequest;
import com.environment.backend.dto.request.ThresholdRuleItemRequest;
import com.environment.backend.dto.response.ThresholdRuleResponse;
import com.environment.backend.entity.Device;
import com.environment.backend.entity.EnvironmentData;
import com.environment.backend.entity.ThresholdRule;
import com.environment.backend.exception.BusinessException;
import com.environment.backend.mapper.ThresholdRuleMapper;
import com.environment.backend.service.CommandService;
import com.environment.backend.service.DeviceService;
import com.environment.backend.service.ThresholdRuleService;
import lombok.RequiredArgsConstructor;
import lombok.extern.slf4j.Slf4j;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.math.BigDecimal;
import java.time.Instant;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Objects;

@Service
@RequiredArgsConstructor
@Slf4j
public class ThresholdRuleServiceImpl implements ThresholdRuleService {

    private final ThresholdRuleMapper thresholdRuleMapper;
    private final DeviceService deviceService;
    private final CommandService commandService;

    @Override
    public List<ThresholdRuleResponse> listByDeviceId(String deviceId, Long userId) {
        Device device = getDeviceAndCheckOwner(deviceId, userId);
        return fetchByDeviceId(device.getDeviceId()).stream().map(this::toResponse).toList();
    }

    @Override
    @Transactional
    public List<ThresholdRuleResponse> replaceRules(String deviceId, List<ThresholdRuleItemRequest> rules, Long userId) {
        Device device = getDeviceAndCheckOwner(deviceId, userId);

        List<String> sensors = parseJsonList(device.getSensors());
        List<String> actuators = parseJsonList(device.getActuators());

        thresholdRuleMapper.delete(new LambdaQueryWrapper<ThresholdRule>()
                .eq(ThresholdRule::getDeviceId, deviceId));

        List<ThresholdRule> saved = new ArrayList<>();
        for (ThresholdRuleItemRequest request : rules) {
            validateRule(request, sensors, actuators);

            ThresholdRule rule = new ThresholdRule();
            rule.setDeviceId(deviceId);
            rule.setSensorKey(request.getSensorKey().trim());
            rule.setOperator(normalizeOperator(request.getOperator()));
            rule.setThresholdValue(request.getThresholdValue());
            rule.setCommandType(request.getCommandType().trim());
            rule.setCommandValue(request.getCommandValue());
            rule.setTargetBoard(normalizeTargetBoard(request.getTargetBoard()));
            rule.setEnabled(request.getEnabled() == null ? Boolean.TRUE : request.getEnabled());
            rule.setCooldownSeconds(Math.max(0, request.getCooldownSeconds() == null ? 0 : request.getCooldownSeconds()));
            thresholdRuleMapper.insert(rule);
            saved.add(rule);
        }

        return saved.stream().map(this::toResponse).toList();
    }

    @Override
    public void evaluateAndTrigger(String deviceId, EnvironmentData data) {
        Device device = deviceService.getByDeviceId(deviceId);
        if (device == null || device.getUserId() == null) {
            return;
        }

        List<ThresholdRule> rules = fetchEnabledByDeviceId(deviceId);
        if (rules.isEmpty()) {
            return;
        }

        for (ThresholdRule rule : rules) {
            BigDecimal sensorValue = extractSensorValue(data, rule.getSensorKey());
            if (sensorValue == null || !isTriggered(rule, sensorValue) || inCooldown(rule)) {
                continue;
            }

            SendCommandRequest request = new SendCommandRequest();
            request.setDeviceId(deviceId);
            request.setCommandType(rule.getCommandType());
            request.setCommandValue(rule.getCommandValue());
            request.setSource("rule");
            request.setTargetBoard(rule.getTargetBoard());

            try {
                commandService.sendCommand(request, device.getUserId());
                thresholdRuleMapper.update(null, new LambdaUpdateWrapper<ThresholdRule>()
                        .eq(ThresholdRule::getId, rule.getId())
                        .set(ThresholdRule::getLastTriggeredAt, new Date()));
                log.info("Threshold rule triggered. deviceId={}, ruleId={}, sensor={}, value={}",
                        deviceId, rule.getId(), rule.getSensorKey(), sensorValue);
            } catch (Exception ex) {
                log.error("Threshold rule command failed. deviceId={}, ruleId={}", deviceId, rule.getId(), ex);
            }
        }
    }

    private Device getDeviceAndCheckOwner(String deviceId, Long userId) {
        Device device = deviceService.getByDeviceId(deviceId);
        if (device == null || !Objects.equals(device.getUserId(), userId)) {
            throw new BusinessException("设备不存在或无权限");
        }
        return device;
    }

    private List<ThresholdRule> fetchByDeviceId(String deviceId) {
        return thresholdRuleMapper.selectList(new LambdaQueryWrapper<ThresholdRule>()
                .eq(ThresholdRule::getDeviceId, deviceId)
                .orderByAsc(ThresholdRule::getId));
    }

    private List<ThresholdRule> fetchEnabledByDeviceId(String deviceId) {
        return thresholdRuleMapper.selectList(new LambdaQueryWrapper<ThresholdRule>()
                .eq(ThresholdRule::getDeviceId, deviceId)
                .eq(ThresholdRule::getEnabled, true)
                .orderByAsc(ThresholdRule::getId));
    }

    private void validateRule(ThresholdRuleItemRequest request, List<String> sensors, List<String> actuators) {
        String sensorKey = request.getSensorKey().trim();
        String commandType = request.getCommandType().trim();
        if (!Constants.CAPABILITIES.get("sensors").contains(sensorKey)) {
            throw new BusinessException("不支持的传感器字段: " + sensorKey);
        }
        if (!Constants.CAPABILITIES.get("actuators").contains(commandType)) {
            throw new BusinessException("不支持的执行器类型: " + commandType);
        }
        if (!sensors.contains(sensorKey)) {
            throw new BusinessException("设备未配置该传感器: " + sensorKey);
        }
        if (!actuators.contains(commandType)) {
            throw new BusinessException("设备未配置该执行器: " + commandType);
        }

        normalizeOperator(request.getOperator());
        normalizeTargetBoard(request.getTargetBoard());
        if (request.getCooldownSeconds() != null && request.getCooldownSeconds() < 0) {
            throw new BusinessException("cooldownSeconds 不能小于0");
        }
    }

    private String normalizeOperator(String operator) {
        if (operator == null || operator.isBlank()) {
            throw new BusinessException("operator 不能为空");
        }

        String normalized = operator.trim().toLowerCase();
        return switch (normalized) {
            case ">", "gt" -> "gt";
            case ">=", "gte" -> "gte";
            case "<", "lt" -> "lt";
            case "<=", "lte" -> "lte";
            default -> throw new BusinessException("operator 仅支持 gt/gte/lt/lte 或 >/>=/</<=");
        };
    }

    private String normalizeTargetBoard(String targetBoard) {
        if (targetBoard == null || targetBoard.isBlank()) {
            return "control";
        }

        String normalized = targetBoard.trim().toLowerCase();
        if (!"control".equals(normalized) && !"display".equals(normalized) && !"collector".equals(normalized)) {
            throw new BusinessException("targetBoard仅支持 control / display / collector");
        }
        return normalized;
    }

    private boolean isTriggered(ThresholdRule rule, BigDecimal value) {
        return switch (rule.getOperator()) {
            case "gt" -> value.compareTo(rule.getThresholdValue()) > 0;
            case "gte" -> value.compareTo(rule.getThresholdValue()) >= 0;
            case "lt" -> value.compareTo(rule.getThresholdValue()) < 0;
            case "lte" -> value.compareTo(rule.getThresholdValue()) <= 0;
            default -> false;
        };
    }

    private boolean inCooldown(ThresholdRule rule) {
        if (rule.getCooldownSeconds() == null || rule.getCooldownSeconds() <= 0 || rule.getLastTriggeredAt() == null) {
            return false;
        }

        long elapsedSeconds = Instant.now().getEpochSecond() - rule.getLastTriggeredAt().toInstant().getEpochSecond();
        return elapsedSeconds < rule.getCooldownSeconds();
    }

    private List<String> parseJsonList(String value) {
        try {
            if (value == null || value.isBlank()) {
                return new ArrayList<>();
            }
            return JSON.parseArray(value, String.class);
        } catch (Exception ex) {
            return new ArrayList<>();
        }
    }

    private BigDecimal extractSensorValue(EnvironmentData data, String sensorKey) {
        return switch (sensorKey) {
            case "air_temperature" -> data.getAirTemperature();
            case "air_humidity" -> data.getAirHumidity();
            case "co2" -> toBigDecimal(data.getCo2());
            case "air_quality" -> toBigDecimal(data.getAirQuality());
            case "light_intensity" -> data.getLightIntensity();
            case "smoke" -> data.getSmoke();
            case "flame" -> toBigDecimal(data.getFlame());
            case "soil_temperature" -> data.getSoilTemperature();
            case "soil_humidity" -> data.getSoilHumidity();
            case "soil_ph" -> data.getSoilPh();
            case "soil_nitrogen" -> data.getSoilNitrogen();
            case "soil_phosphorus" -> data.getSoilPhosphorus();
            case "soil_potassium" -> data.getSoilPotassium();
            default -> null;
        };
    }

    private BigDecimal toBigDecimal(Integer value) {
        if (value == null) {
            return null;
        }
        return BigDecimal.valueOf(value);
    }

    private ThresholdRuleResponse toResponse(ThresholdRule rule) {
        ThresholdRuleResponse response = new ThresholdRuleResponse();
        response.setId(rule.getId());
        response.setDeviceId(rule.getDeviceId());
        response.setSensorKey(rule.getSensorKey());
        response.setOperator(rule.getOperator());
        response.setThresholdValue(rule.getThresholdValue());
        response.setCommandType(rule.getCommandType());
        response.setCommandValue(rule.getCommandValue());
        response.setTargetBoard(rule.getTargetBoard());
        response.setEnabled(rule.getEnabled());
        response.setCooldownSeconds(rule.getCooldownSeconds());
        response.setLastTriggeredAt(rule.getLastTriggeredAt());
        response.setCreateTime(rule.getCreateTime());
        response.setUpdateTime(rule.getUpdateTime());
        return response;
    }
}

