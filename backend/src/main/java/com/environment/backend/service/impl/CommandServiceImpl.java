package com.environment.backend.service.impl;

import com.alibaba.fastjson.JSON;
import com.alibaba.fastjson.JSONObject;
import com.environment.backend.dto.request.SendCommandRequest;
import com.environment.backend.entity.Command;
import com.environment.backend.entity.Device;
import com.environment.backend.exception.BusinessException;
import com.environment.backend.mapper.CommandMapper;
import com.environment.backend.mqtt.MqttSender;
import com.environment.backend.service.CommandService;
import com.environment.backend.service.DeviceService;
import lombok.RequiredArgsConstructor;
import lombok.extern.slf4j.Slf4j;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.util.Date;
import java.util.List;
import java.util.stream.Collectors;
import java.util.Objects;

@Service
@RequiredArgsConstructor
@Slf4j
public class CommandServiceImpl implements CommandService {

    private final CommandMapper commandMapper;
    private final DeviceService deviceService;
    private final MqttSender mqttSender;

    @Override
    @Transactional
    public void sendCommand(SendCommandRequest request, Long userId) {
        Device device = deviceService.getByDeviceId(request.getDeviceId());
        if (device == null || !Objects.equals(device.getUserId(), userId)) {
            throw new BusinessException("设备不存在或无权限");
        }

        // 检查命令类型是否在设备的 actuators 中
        List<String> actuators = JSON.parseArray(device.getActuators(), String.class);
        if (actuators == null || !actuators.contains(request.getCommandType())) {
            throw new BusinessException("设备不支持该命令类型");
        }

        Command command = new Command();
        command.setDeviceId(request.getDeviceId());
        command.setCommandType(request.getCommandType());
        command.setCommandValue(request.getCommandValue());
        command.setSource(normalizeSource(request.getSource()));
        command.setAdviceId(request.getAdviceId());
        command.setStatus(0);
        commandMapper.insert(command);

        JSONObject msg = new JSONObject();
        String targetBoard = normalizeTargetBoard(request.getTargetBoard());
        msg.put("commandId", command.getId());
        msg.put("type", request.getCommandType());
        msg.put("value", request.getCommandValue());
        msg.put("targetBoard", targetBoard);
        String topic = "iot/device/" + request.getDeviceId() + "/command/" + targetBoard;

        try {
            mqttSender.send(topic, msg.toJSONString());
            command.setStatus(1);
            command.setSendTime(new Date());
            commandMapper.updateById(command);
            log.info("Command sent to device {}, targetBoard={}, commandId={}",
                    request.getDeviceId(), targetBoard, command.getId());
        } catch (Exception e) {
            log.error("Failed to send command to device {}", request.getDeviceId(), e);
            command.setStatus(3);
            command.setResultMessage(e.getMessage());
            commandMapper.updateById(command);
            throw new BusinessException("命令发送失败");
        }
    }

    @Override
    @Transactional
    public void handleCommandAck(String deviceId, String payload) {
        JSONObject json = JSON.parseObject(payload);
        Long commandId = json.getLong("commandId");
        if (commandId == null) {
            log.warn("Ignore ACK without commandId. deviceId={}, payload={}", deviceId, payload);
            return;
        }

        String result = json.getString("result");
        String message = json.getString("message");

        Command command = commandMapper.selectById(commandId);
        if (command == null) {
            log.warn("ACK command not found. deviceId={}, commandId={}", deviceId, commandId);
            return;
        }

        if (!Objects.equals(command.getDeviceId(), deviceId)) {
            log.warn("ACK device mismatch. ackDeviceId={}, commandDeviceId={}, commandId={}",
                    deviceId, command.getDeviceId(), commandId);
            return;
        }

        String normalizedResult = result == null ? "" : result.trim().toLowerCase();
        if ("accepted".equals(normalizedResult)) {
            // accepted means the control board has received the command but has not finished execution yet.
            command.setStatus(1);
            command.setResultMessage(message == null || message.isBlank() ? "accepted" : message);
            commandMapper.updateById(command);
            return;
        }

        if ("done".equals(normalizedResult) || "success".equals(normalizedResult)) {
            command.setStatus(2);
        } else if ("failed".equals(normalizedResult)) {
            command.setStatus(3);
        } else {
            log.warn("Unknown ACK result, fallback to failed. deviceId={}, commandId={}, result={}",
                    deviceId, commandId, result);
            command.setStatus(3);
        }

        command.setExecuteTime(new Date());
        command.setResultMessage(message);
        commandMapper.updateById(command);
    }

    @Override
    public List<Command> getUserCommands(Long userId, String deviceId, int limit) {
        int safeLimit = Math.max(1, Math.min(limit, 100));

        if (deviceId != null && !deviceId.isBlank()) {
            Device device = deviceService.getByDeviceId(deviceId);
            if (device == null || !Objects.equals(device.getUserId(), userId)) {
                throw new BusinessException("设备不存在或无权限");
            }

            return commandMapper.selectList(new com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper<Command>()
                    .eq(Command::getDeviceId, deviceId)
                    .orderByDesc(Command::getCreateTime)
                    .last("LIMIT " + safeLimit));
        }

        List<String> deviceIds = deviceService.getUserDevices(userId).stream()
                .map(com.environment.backend.dto.response.DeviceResponse::getDeviceId)
                .collect(Collectors.toList());
        if (deviceIds.isEmpty()) {
            return java.util.Collections.emptyList();
        }

        return commandMapper.selectList(new com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper<Command>()
                .in(Command::getDeviceId, deviceIds)
                .orderByDesc(Command::getCreateTime)
                .last("LIMIT " + safeLimit));
    }

    @Override
    public List<Command> getCommandsByAdviceId(Long userId, Long adviceId) {
        if (adviceId == null) {
            return java.util.Collections.emptyList();
        }

        List<String> deviceIds = deviceService.getUserDevices(userId).stream()
                .map(com.environment.backend.dto.response.DeviceResponse::getDeviceId)
                .collect(Collectors.toList());
        if (deviceIds.isEmpty()) {
            return java.util.Collections.emptyList();
        }

        return commandMapper.selectList(new com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper<Command>()
                .eq(Command::getAdviceId, adviceId)
                .in(Command::getDeviceId, deviceIds)
                .orderByDesc(Command::getCreateTime));
    }

    private String normalizeSource(String source) {
        if (source == null || source.isBlank()) {
            return "manual";
        }

        String normalized = source.trim().toLowerCase();
        if (!"manual".equals(normalized) && !"ai".equals(normalized) && !"rule".equals(normalized)) {
            throw new BusinessException("命令来源仅支持 manual / ai / rule");
        }
        return normalized;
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
}