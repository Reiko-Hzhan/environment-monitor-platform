package com.environment.backend.service.impl;

import com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper;
import com.environment.backend.entity.AiAdvice;
import com.environment.backend.entity.Device;
import com.environment.backend.entity.EnvironmentData;
import com.environment.backend.exception.BusinessException;
import com.environment.backend.mapper.AiAdviceMapper;
import com.environment.backend.service.AiAdviceService;
import com.environment.backend.service.AiService;
import com.environment.backend.service.DeviceService;
import com.environment.backend.service.EnvironmentDataService;
import lombok.RequiredArgsConstructor;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.util.List;
import java.util.Objects;

@Service
@RequiredArgsConstructor
public class AiAdviceServiceImpl implements AiAdviceService {

    private final AiAdviceMapper adviceMapper;
    private final DeviceService deviceService;
    private final EnvironmentDataService environmentDataService;
    private final AiService aiService;

    @Override
    public void saveAdvice(Long userId, String deviceId, String advice) {
        saveAdviceWithEntity(userId, deviceId, advice);
    }

    @Override
    public AiAdvice saveAdviceWithEntity(Long userId, String deviceId, String advice) {
        AiAdvice entity = new AiAdvice();
        entity.setUserId(userId);
        entity.setDeviceId(deviceId);
        entity.setAdviceText(advice);
        adviceMapper.insert(entity);
        return entity;
    }

    @Override
    public List<AiAdvice> getUserAdvices(Long userId, String deviceId) {
        LambdaQueryWrapper<AiAdvice> wrapper = new LambdaQueryWrapper<>();
        wrapper.eq(AiAdvice::getUserId, userId);
        if (deviceId != null) {
            wrapper.eq(AiAdvice::getDeviceId, deviceId);
        }
        wrapper.orderByDesc(AiAdvice::getCreateTime);
        return adviceMapper.selectList(wrapper);
    }

    @Override
    public AiAdvice getUserAdviceById(Long userId, Long adviceId) {
        LambdaQueryWrapper<AiAdvice> wrapper = new LambdaQueryWrapper<>();
        wrapper.eq(AiAdvice::getId, adviceId)
                .eq(AiAdvice::getUserId, userId);
        return adviceMapper.selectOne(wrapper);
    }

    @Override
    @Transactional
    public String generateAdviceForDevice(String deviceId, Long userId) {
        Device device = deviceService.getByDeviceId(deviceId);
        if (device == null || !Objects.equals(device.getUserId(), userId)) {
            throw new BusinessException("设备不存在或无权限");
        }

        List<EnvironmentData> recent = environmentDataService.getRecentByDeviceId(deviceId, 1);
        if (recent.isEmpty()) {
            throw new BusinessException("该设备暂无环境数据，无法生成建议");
        }
        EnvironmentData data = recent.get(0);

        String scenario = detectScenario(device.getDeviceName(), device.getDescription());

        // 动态构建提示词（只包含非空字段）
        StringBuilder prompt = new StringBuilder();
        prompt.append("你是环境监测建议助手。请根据设备场景给出简洁、可执行的建议，不要长篇报告。")
                .append("场景模式：").append(scenario)
                .append("。用户ID：").append(device.getUserId())
                .append("，设备ID：").append(device.getDeviceId())
                .append("，设备名称：").append(device.getDeviceName() == null ? "未知" : device.getDeviceName())
                .append("，当前环境参数：");

        // 空气参数
        if (data.getAirTemperature() != null) {
            prompt.append("空气温度").append(data.getAirTemperature()).append("℃，");
        }
        if (data.getAirHumidity() != null) {
            prompt.append("空气湿度").append(data.getAirHumidity()).append("%RH，");
        }
        if (data.getCo2() != null) {
            prompt.append("二氧化碳浓度").append(data.getCo2()).append("ppm，");
        }
        if (data.getAirQuality() != null) {
            prompt.append("空气质量指数").append(data.getAirQuality()).append("，");
        }
        if (data.getLightIntensity() != null) {
            prompt.append("光照强度").append(data.getLightIntensity()).append("lux，");
        }

        // 土壤参数
        if (data.getSoilTemperature() != null) {
            prompt.append("土壤温度").append(data.getSoilTemperature()).append("℃，");
        }
        if (data.getSoilHumidity() != null) {
            prompt.append("土壤湿度").append(data.getSoilHumidity()).append("%，");
        }
        if (data.getSoilPh() != null) {
            prompt.append("土壤pH值").append(data.getSoilPh()).append("，");
        }
        if (data.getSoilNitrogen() != null) {
            prompt.append("土壤氮含量").append(data.getSoilNitrogen()).append("mg/kg，");
        }
        if (data.getSoilPhosphorus() != null) {
            prompt.append("土壤磷含量").append(data.getSoilPhosphorus()).append("mg/kg，");
        }
        if (data.getSoilPotassium() != null) {
            prompt.append("土壤钾含量").append(data.getSoilPotassium()).append("mg/kg，");
        }

        // 安全参数
        if (data.getSmoke() != null) {
            prompt.append("烟雾浓度").append(data.getSmoke()).append("ppm，");
        }
        if (data.getFlame() != null) {
            prompt.append("火焰检测").append(data.getFlame() == 1 ? "有火焰" : "无火焰").append("，");
        }

        // 去掉末尾逗号
        if (prompt.charAt(prompt.length() - 1) == '，') {
            prompt.deleteCharAt(prompt.length() - 1);
        }

        prompt.append("。输出要求：")
                .append("1) 优先识别异常项并给出可执行动作；")
                .append("2) 按编号输出，最多4条，每条不超过35个字；")
                .append("3) 每条格式为【异常项】+【动作】+【目标】；")
                .append("4) 若无明显异常，仅输出1条巡检建议。")
                .append(buildScenarioInstruction(scenario));

        String advice = aiService.callAi(prompt.toString());
        saveAdvice(userId, deviceId, advice);
        return advice;
    }

    private String detectScenario(String deviceName, String description) {
        String source = ((deviceName == null ? "" : deviceName) + " " + (description == null ? "" : description)).toLowerCase();

        if (containsAny(source, "实验室", "实验", "lab", "laboratory")) {
            return "实验室";
        }
        if (containsAny(source, "教室", "课堂", "classroom")) {
            return "教室";
        }
        if (containsAny(source, "温室", "大棚", "greenhouse")) {
            return "温室";
        }
        return "通用";
    }

    private boolean containsAny(String text, String... keywords) {
        for (String keyword : keywords) {
            if (text.contains(keyword.toLowerCase())) {
                return true;
            }
        }
        return false;
    }

    private String buildScenarioInstruction(String scenario) {
        if ("实验室".equals(scenario)) {
            return "请优先关注温湿度稳定性、空气质量与安全风险。";
        }
        if ("教室".equals(scenario)) {
            return "请优先关注舒适度、CO2与空气流通改善动作。";
        }
        if ("温室".equals(scenario)) {
            return "请结合温室管理场景，优先关注作物相关环境控制。";
        }
        return "请使用通用室内环境标准，不默认农业场景。";
    }
}