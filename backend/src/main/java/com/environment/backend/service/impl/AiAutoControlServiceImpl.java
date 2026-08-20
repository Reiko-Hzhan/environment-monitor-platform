package com.environment.backend.service.impl;

import com.alibaba.fastjson.JSON;
import com.alibaba.fastjson.JSONObject;
import com.environment.backend.dto.request.SendCommandRequest;
import com.environment.backend.dto.response.AiAutoControlResponse;
import com.environment.backend.entity.AiAdvice;
import com.environment.backend.entity.Device;
import com.environment.backend.entity.EnvironmentData;
import com.environment.backend.exception.BusinessException;
import com.environment.backend.service.AiAdviceService;
import com.environment.backend.service.AiAutoControlService;
import com.environment.backend.service.AiService;
import com.environment.backend.service.CommandService;
import com.environment.backend.service.DeviceService;
import com.environment.backend.service.EnvironmentDataService;
import lombok.RequiredArgsConstructor;
import lombok.extern.slf4j.Slf4j;
import org.springframework.stereotype.Service;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

@Service
@RequiredArgsConstructor
@Slf4j
public class AiAutoControlServiceImpl implements AiAutoControlService {

    /**
     * 自动执行阈值，低于这个值只给建议，不自动下发命令
     */
    private static final double AUTO_EXECUTE_THRESHOLD = 0.80d;

    private final AiService aiService;
    private final DeviceService deviceService;
    private final EnvironmentDataService environmentDataService;
    private final AiAdviceService aiAdviceService;
    private final CommandService commandService;

    @Override
    public AiAutoControlResponse generateAndExecute(String deviceId, Long userId) {
        Device device = deviceService.getByDeviceId(deviceId);
        if (device == null || !Objects.equals(device.getUserId(), userId)) {
            throw new BusinessException("设备不存在或无权限");
        }

        List<EnvironmentData> recent = environmentDataService.getRecentByDeviceId(deviceId, 1);
        if (recent == null || recent.isEmpty()) {
            throw new BusinessException("该设备暂无环境数据，无法生成建议");
        }

        EnvironmentData data = recent.get(0);
        String prompt = buildPrompt(device, data);

        String aiText = aiService.callAi(prompt);
        JSONObject aiJson = tryParseJson(aiText);

        // 兼容两种情况：
        // 1. AI按JSON返回：{"advice":"...","autoExecute":true,"commandType":"pump","commandValue":"ON","confidence":0.91}
        // 2. AI直接返回自然语言：那就只保存建议，不自动执行
        String advice = aiJson.getString("advice");
        if (advice == null || advice.isBlank()) {
            advice = aiText;
        }

        AiAdvice savedAdvice = aiAdviceService.saveAdviceWithEntity(userId, deviceId, advice);

        AiAutoControlResponse response = new AiAutoControlResponse();
        response.setAdvice(advice);
        response.setAutoExecuted(false);
        response.setMessage("AI建议已保存，未自动执行");

        String commandType = aiJson.getString("commandType");
        String commandValue = aiJson.getString("commandValue");
        Double confidence = aiJson.containsKey("confidence") ? aiJson.getDouble("confidence") : null;
        Boolean autoExecute = aiJson.getBoolean("autoExecute");

        response.setCommandType(commandType);
        response.setCommandValue(commandValue);
        response.setConfidence(confidence);

        if (!Boolean.TRUE.equals(autoExecute)) {
            response.setMessage("AI建议已保存，AI未建议自动执行");
            return response;
        }

        if (confidence == null || confidence < AUTO_EXECUTE_THRESHOLD) {
            response.setMessage("AI建议已保存，置信度不足，未自动执行");
            return response;
        }

        if (commandType == null || commandType.isBlank() || commandValue == null || commandValue.isBlank()) {
            response.setMessage("AI建议已保存，但缺少可执行命令字段");
            return response;
        }

        List<String> actuators = parseList(device.getActuators());
        if (actuators == null || !actuators.contains(commandType)) {
            response.setMessage("AI建议已保存，但设备不支持该执行器");
            return response;
        }

        try {
            SendCommandRequest request = new SendCommandRequest();
            request.setDeviceId(deviceId);
            request.setCommandType(commandType);
            request.setCommandValue(commandValue);
            request.setSource("ai");
            request.setAdviceId(savedAdvice == null ? null : savedAdvice.getId());

            commandService.sendCommand(request, userId);

            response.setAutoExecuted(true);
            response.setMessage("AI建议已保存，并已自动下发命令");
            return response;
        } catch (Exception e) {
            log.error("AI自动下发命令失败，deviceId={}", deviceId, e);
            response.setMessage("AI建议已保存，但自动下发失败：" + e.getMessage());
            return response;
        }
    }

    private String buildPrompt(Device device, EnvironmentData data) {
        StringBuilder prompt = new StringBuilder();
        prompt.append("你是一个物联网环境控制决策引擎。");
        prompt.append("请严格只输出JSON，不要输出任何额外解释、不要使用Markdown代码块。");
        prompt.append("JSON格式如下：");
        prompt.append("{")
                .append("\"advice\":\"中文建议文本\",")
                .append("\"autoExecute\":true,")
                .append("\"commandType\":\"fan/pump/light/heater/humidifier/alarm/buzzer/backup/backup_1等\",")
                .append("\"commandValue\":\"ON/OFF/数值\",")
                .append("\"confidence\":0.0,")
                .append("\"reason\":\"简短原因\"")
                .append("}");
        prompt.append("如果不建议自动执行，请将autoExecute设为false，并且commandType、commandValue可为空。");

        List<String> actuators = parseList(device.getActuators());
        if (actuators != null && !actuators.isEmpty()) {
            prompt.append("该设备支持的执行器有：").append(String.join(",", actuators)).append("。");
        }
        prompt.append("只能从设备支持的执行器中选择命令类型，不能输出设备不支持的执行器。");
        prompt.append("设备ID：").append(device.getDeviceId()).append("，设备名称：").append(device.getDeviceName()).append("。");

        List<String> parts = new ArrayList<>();
        if (data.getAirTemperature() != null) parts.add("空气温度=" + data.getAirTemperature() + "℃");
        if (data.getAirHumidity() != null) parts.add("空气湿度=" + data.getAirHumidity() + "%RH");
        if (data.getCo2() != null) parts.add("CO2=" + data.getCo2() + "ppm");
        if (data.getAirQuality() != null) parts.add("空气质量指数=" + data.getAirQuality());
        if (data.getLightIntensity() != null) parts.add("光照强度=" + data.getLightIntensity() + "lux");
        if (data.getSmoke() != null) parts.add("烟雾浓度=" + data.getSmoke() + "ppm");
        if (data.getFlame() != null) parts.add("火焰检测=" + (data.getFlame() == 1 ? "有火焰" : "无火焰"));
        if (data.getSoilTemperature() != null) parts.add("土壤温度=" + data.getSoilTemperature() + "℃");
        if (data.getSoilHumidity() != null) parts.add("土壤湿度=" + data.getSoilHumidity() + "%");
        if (data.getSoilPh() != null) parts.add("土壤pH=" + data.getSoilPh());
        if (data.getSoilNitrogen() != null) parts.add("土壤氮=" + data.getSoilNitrogen() + "mg/kg");
        if (data.getSoilPhosphorus() != null) parts.add("土壤磷=" + data.getSoilPhosphorus() + "mg/kg");
        if (data.getSoilPotassium() != null) parts.add("土壤钾=" + data.getSoilPotassium() + "mg/kg");

        prompt.append("当前环境数据：").append(String.join("，", parts)).append("。");
        prompt.append("请结合环境管理规范给出建议，必要时给出单一明确的自动控制动作。");

        return prompt.toString();
    }

    private JSONObject tryParseJson(String text) {
        if (text == null || text.isBlank()) {
            return new JSONObject();
        }

        String raw = text.trim();

        // 兼容 AI 返回 ```json ... ``` 的情况
        if (raw.startsWith("```")) {
            raw = raw.replaceFirst("(?s)^```json\\s*", "");
            raw = raw.replaceFirst("(?s)^```\\s*", "");
            raw = raw.replaceFirst("(?s)```$", "");
            raw = raw.trim();
        }

        try {
            return JSON.parseObject(raw);
        } catch (Exception e) {
            log.warn("AI返回内容不是有效JSON，按纯建议文本处理：{}", text);
            return new JSONObject();
        }
    }

    private List<String> parseList(String jsonArrayText) {
        try {
            if (jsonArrayText == null || jsonArrayText.isBlank()) {
                return new ArrayList<>();
            }
            return JSON.parseArray(jsonArrayText, String.class);
        } catch (Exception e) {
            log.warn("解析设备执行器列表失败：{}", jsonArrayText, e);
            return new ArrayList<>();
        }
    }
}
