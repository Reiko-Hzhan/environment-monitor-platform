package com.environment.backend.service.impl;

import com.alibaba.fastjson.JSON;
import com.alibaba.fastjson.JSONObject;
import com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper;
import com.environment.backend.dto.response.EnvironmentDataPointResponse;
import com.environment.backend.dto.response.DeviceResponse;
import com.environment.backend.dto.response.EnvironmentDashboardResponse;
import com.environment.backend.dto.response.ParameterStat;
import com.environment.backend.entity.Device;
import com.environment.backend.entity.EnvironmentData;
import com.environment.backend.exception.BusinessException;
import com.environment.backend.mapper.EnvironmentDataMapper;
import com.environment.backend.mqtt.MqttSender;
import com.environment.backend.service.DeviceService;
import com.environment.backend.service.EnvironmentDataService;
import com.environment.backend.service.ThresholdRuleService;
import lombok.RequiredArgsConstructor;
import lombok.extern.slf4j.Slf4j;
import org.springframework.stereotype.Service;

import java.math.BigDecimal;
import java.math.RoundingMode;
import java.time.Instant;
import java.time.temporal.ChronoUnit;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;

@Service
@RequiredArgsConstructor
@Slf4j
public class EnvironmentDataServiceImpl implements EnvironmentDataService {

    private final EnvironmentDataMapper dataMapper;
    private final DeviceService deviceService;
    private final MqttSender mqttSender;
    private final ThresholdRuleService thresholdRuleService;

    @Override
    public void saveData(String deviceId, String payload) {
        JSONObject json = JSON.parseObject(payload);
        JSONObject data = json.getJSONObject("data");
        String collectTimeStr = json.getString("collectTime");
        // 假设 collectTime 格式为 "yyyy-MM-dd HH:mm:ss" 或 ISO 格式
        Date collectTime = java.sql.Timestamp.valueOf(collectTimeStr.replace("T", " "));

        EnvironmentData entity = new EnvironmentData();
        entity.setDeviceId(deviceId);
        entity.setCollectTime(collectTime);

        // 空气参数
        if (data.containsKey("air_temperature")) {
            entity.setAirTemperature(data.getBigDecimal("air_temperature"));
        }
        if (data.containsKey("air_humidity")) {
            entity.setAirHumidity(data.getBigDecimal("air_humidity"));
        }
        if (data.containsKey("co2")) {
            entity.setCo2(data.getInteger("co2"));
        }
        if (data.containsKey("air_quality")) {
            entity.setAirQuality(data.getInteger("air_quality"));
        }
        if (data.containsKey("light_intensity")) {
            entity.setLightIntensity(data.getBigDecimal("light_intensity"));
        }

        // 安全参数
        if (data.containsKey("smoke")) {
            entity.setSmoke(data.getBigDecimal("smoke"));
        }
        if (data.containsKey("flame")) {
            entity.setFlame(data.getInteger("flame"));
        }

        // 土壤参数
        if (data.containsKey("soil_temperature")) {
            entity.setSoilTemperature(data.getBigDecimal("soil_temperature"));
        }
        if (data.containsKey("soil_humidity")) {
            entity.setSoilHumidity(data.getBigDecimal("soil_humidity"));
        }
        if (data.containsKey("soil_ph")) {
            entity.setSoilPh(data.getBigDecimal("soil_ph"));
        }
        if (data.containsKey("soil_nitrogen")) {
            entity.setSoilNitrogen(data.getBigDecimal("soil_nitrogen"));
        }
        if (data.containsKey("soil_phosphorus")) {
            entity.setSoilPhosphorus(data.getBigDecimal("soil_phosphorus"));
        }
        if (data.containsKey("soil_potassium")) {
            entity.setSoilPotassium(data.getBigDecimal("soil_potassium"));
        }

        dataMapper.insert(entity);

        // Evaluate threshold rules on fresh telemetry and trigger automatic commands when matched.
        thresholdRuleService.evaluateAndTrigger(deviceId, entity);

        // A/B boards do not use local bus: broadcast latest telemetry to cloud for board B subscriptions.
        publishLatestTelemetry(deviceId, payload);

        // 数据上报可视为设备心跳，刷新在线状态，避免仅依赖/status导致误判离线。
        deviceService.updateDeviceStatus(deviceId, 1);
        log.info("Environment data saved for device {}", deviceId);
    }

    private void publishLatestTelemetry(String deviceId, String payload) {
        String latestTopic = "iot/device/" + deviceId + "/telemetry/latest";
        try {
            mqttSender.send(latestTopic, payload);
        } catch (Exception ex) {
            log.warn("Publish latest telemetry failed. topic={}, deviceId={}", latestTopic, deviceId, ex);
        }
    }

    @Override
    public List<EnvironmentData> getRecentByDeviceId(String deviceId, int limit) {
        LambdaQueryWrapper<EnvironmentData> wrapper = new LambdaQueryWrapper<>();
        wrapper.eq(EnvironmentData::getDeviceId, deviceId)
                .orderByDesc(EnvironmentData::getCollectTime)
                .last("LIMIT " + limit);
        return dataMapper.selectList(wrapper);
    }

    @Override
    public EnvironmentDashboardResponse getDeviceDashboard(String deviceId, Long userId, String range) {
        Device device = deviceService.getByDeviceId(deviceId);
        if (device == null || !Objects.equals(device.getUserId(), userId)) {
            throw new BusinessException("设备不存在或无权限");
        }

        int hours = parseRange(range);
        Date endTime = new Date();
        Date startTime = Date.from(Instant.now().minus(hours, ChronoUnit.HOURS));

        LambdaQueryWrapper<EnvironmentData> wrapper = new LambdaQueryWrapper<>();
        wrapper.eq(EnvironmentData::getDeviceId, deviceId)
                .ge(EnvironmentData::getCollectTime, startTime)
                .le(EnvironmentData::getCollectTime, endTime)
                .orderByAsc(EnvironmentData::getCollectTime);
        List<EnvironmentData> records = dataMapper.selectList(wrapper);

        EnvironmentDashboardResponse response = new EnvironmentDashboardResponse();
        response.setDevice(convertToDeviceResponse(device));
        response.setRange(hours + "h");
        response.setStartTime(startTime);
        response.setEndTime(endTime);
        response.setCurveData(buildCurveData(records));
        response.setStats(buildStats(records));
        return response;
    }

    private int parseRange(String range) {
        if (range == null || range.isBlank()) {
            return 24;
        }
        String normalized = range.trim().toLowerCase();
        if ("1h".equals(normalized)) {
            return 1;
        }
        if ("24h".equals(normalized)) {
            return 24;
        }
        throw new BusinessException("range仅支持1h或24h");
    }

    private DeviceResponse convertToDeviceResponse(Device device) {
        DeviceResponse response = new DeviceResponse();
        response.setDeviceId(device.getDeviceId());
        response.setDeviceName(device.getDeviceName());
        response.setDescription(device.getDescription());
        response.setStatus(device.getStatus());
        response.setIsActive(device.getIsActive());
        response.setLastSeen(device.getLastSeen());
        response.setCreateTime(device.getCreateTime());
        if (device.getSensors() != null) {
            response.setSensors(JSON.parseArray(device.getSensors(), String.class));
        }
        if (device.getActuators() != null) {
            response.setActuators(JSON.parseArray(device.getActuators(), String.class));
        }
        return response;
    }

    private Map<String, ParameterStat> buildStats(List<EnvironmentData> records) {
        Map<String, ParameterStat> stats = new LinkedHashMap<>();
        stats.put("airTemperature", buildBigDecimalStat(records.stream().map(EnvironmentData::getAirTemperature).toList()));
        stats.put("airHumidity", buildBigDecimalStat(records.stream().map(EnvironmentData::getAirHumidity).toList()));
        stats.put("co2", buildIntegerStat(records.stream().map(EnvironmentData::getCo2).toList()));
        stats.put("airQuality", buildIntegerStat(records.stream().map(EnvironmentData::getAirQuality).toList()));
        stats.put("lightIntensity", buildBigDecimalStat(records.stream().map(EnvironmentData::getLightIntensity).toList()));
        stats.put("smoke", buildBigDecimalStat(records.stream().map(EnvironmentData::getSmoke).toList()));
        stats.put("flame", buildIntegerStat(records.stream().map(EnvironmentData::getFlame).toList()));
        stats.put("soilTemperature", buildBigDecimalStat(records.stream().map(EnvironmentData::getSoilTemperature).toList()));
        stats.put("soilHumidity", buildBigDecimalStat(records.stream().map(EnvironmentData::getSoilHumidity).toList()));
        stats.put("soilPh", buildBigDecimalStat(records.stream().map(EnvironmentData::getSoilPh).toList()));
        stats.put("soilNitrogen", buildBigDecimalStat(records.stream().map(EnvironmentData::getSoilNitrogen).toList()));
        stats.put("soilPhosphorus", buildBigDecimalStat(records.stream().map(EnvironmentData::getSoilPhosphorus).toList()));
        stats.put("soilPotassium", buildBigDecimalStat(records.stream().map(EnvironmentData::getSoilPotassium).toList()));
        return stats;
    }

    private List<EnvironmentDataPointResponse> buildCurveData(List<EnvironmentData> records) {
        return records.stream().map(record -> {
            EnvironmentDataPointResponse point = new EnvironmentDataPointResponse();
            point.setDeviceId(record.getDeviceId());
            point.setCollectTime(record.getCollectTime());
            point.setAirTemperature(record.getAirTemperature());
            point.setAirHumidity(record.getAirHumidity());
            point.setCo2(record.getCo2());
            point.setAirQuality(record.getAirQuality());
            point.setLightIntensity(record.getLightIntensity());
            point.setSmoke(record.getSmoke());
            point.setFlame(record.getFlame());
            point.setSoilTemperature(record.getSoilTemperature());
            point.setSoilHumidity(record.getSoilHumidity());
            point.setSoilPh(record.getSoilPh());
            point.setSoilNitrogen(record.getSoilNitrogen());
            point.setSoilPhosphorus(record.getSoilPhosphorus());
            point.setSoilPotassium(record.getSoilPotassium());
            return point;
        }).toList();
    }

    private ParameterStat buildBigDecimalStat(List<BigDecimal> values) {
        List<BigDecimal> nonNull = values.stream().filter(Objects::nonNull).toList();
        if (nonNull.isEmpty()) {
            return emptyStat();
        }

        BigDecimal sum = BigDecimal.ZERO;
        BigDecimal max = nonNull.get(0);
        BigDecimal min = nonNull.get(0);
        for (BigDecimal value : nonNull) {
            sum = sum.add(value);
            if (value.compareTo(max) > 0) {
                max = value;
            }
            if (value.compareTo(min) < 0) {
                min = value;
            }
        }

        ParameterStat stat = new ParameterStat();
        stat.setAverage(sum.divide(BigDecimal.valueOf(nonNull.size()), 2, RoundingMode.HALF_UP));
        stat.setMax(max);
        stat.setMin(min);
        return stat;
    }

    private ParameterStat buildIntegerStat(List<Integer> values) {
        List<Integer> nonNull = values.stream().filter(Objects::nonNull).toList();
        if (nonNull.isEmpty()) {
            return emptyStat();
        }

        BigDecimal sum = BigDecimal.ZERO;
        Integer max = nonNull.get(0);
        Integer min = nonNull.get(0);
        for (Integer value : nonNull) {
            sum = sum.add(BigDecimal.valueOf(value));
            if (value > max) {
                max = value;
            }
            if (value < min) {
                min = value;
            }
        }

        ParameterStat stat = new ParameterStat();
        stat.setAverage(sum.divide(BigDecimal.valueOf(nonNull.size()), 2, RoundingMode.HALF_UP));
        stat.setMax(BigDecimal.valueOf(max));
        stat.setMin(BigDecimal.valueOf(min));
        return stat;
    }

    private ParameterStat emptyStat() {
        return new ParameterStat();
    }
}