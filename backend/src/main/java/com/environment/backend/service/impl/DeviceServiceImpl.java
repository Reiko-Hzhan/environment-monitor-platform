package com.environment.backend.service.impl;

import com.alibaba.fastjson.JSON;
import com.alibaba.fastjson.JSONObject;
import com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper;
import com.baomidou.mybatisplus.core.toolkit.IdWorker;
import com.environment.backend.dto.request.CreateDeviceRequest;
import com.environment.backend.dto.request.UpdateDeviceRequest;
import com.environment.backend.dto.response.DeviceResponse;
import com.environment.backend.entity.Device;
import com.environment.backend.exception.BusinessException;
import com.environment.backend.mapper.DeviceMapper;
import com.environment.backend.service.DeviceService;
import lombok.RequiredArgsConstructor;
import lombok.extern.slf4j.Slf4j;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.util.Date;
import java.util.List;
import java.util.Objects;
import java.util.stream.Collectors;

@Service
@RequiredArgsConstructor
@Slf4j
public class DeviceServiceImpl implements DeviceService {

    private final DeviceMapper deviceMapper;

    @Override
    public List<DeviceResponse> getUserDevices(Long userId) {
        LambdaQueryWrapper<Device> wrapper = new LambdaQueryWrapper<>();
        wrapper.eq(Device::getUserId, userId);
        List<Device> devices = deviceMapper.selectList(wrapper);
        return devices.stream().map(this::convertToResponse).collect(Collectors.toList());
    }

    @Override
    @Transactional
    public DeviceResponse createDevice(CreateDeviceRequest request, Long userId) {
        String deviceId = String.valueOf(IdWorker.getId());
        Device device = new Device();
        device.setDeviceId(deviceId);
        device.setDeviceName(request.getDeviceName());
        device.setDescription(request.getDescription());
        device.setBatteryLevel(request.getBatteryLevel());
        device.setUserId(userId);
        device.setSensors(JSON.toJSONString(request.getSensors()));
        device.setActuators(JSON.toJSONString(request.getActuators()));
        device.setStatus(0);
        device.setIsActive(false);
        deviceMapper.insert(device);
        return convertToResponse(device);
    }

    @Override
    @Transactional
    public DeviceResponse updateDevice(String deviceId, UpdateDeviceRequest request, Long userId) {
        Device device = getDeviceAndCheckOwner(deviceId, userId);
        if (request.getDeviceName() != null) device.setDeviceName(request.getDeviceName());
        if (request.getDescription() != null) device.setDescription(request.getDescription());
        if (request.getBatteryLevel() != null) device.setBatteryLevel(request.getBatteryLevel());
        if (request.getSensors() != null) device.setSensors(JSON.toJSONString(request.getSensors()));
        if (request.getActuators() != null) device.setActuators(JSON.toJSONString(request.getActuators()));
        deviceMapper.updateById(device);
        return convertToResponse(device);
    }

    @Override
    @Transactional
    public void deleteDevice(String deviceId, Long userId) {
        Device device = getDeviceAndCheckOwner(deviceId, userId);
        deviceMapper.deleteById(device.getId());
    }

    @Override
    public Device getByDeviceId(String deviceId) {
        LambdaQueryWrapper<Device> wrapper = new LambdaQueryWrapper<>();
        wrapper.eq(Device::getDeviceId, deviceId);
        return deviceMapper.selectOne(wrapper);
    }

    @Override
    @Transactional
    public void handleRegister(String deviceId, String payload) {
        Device device = getByDeviceId(deviceId);
        if (device == null) {
            log.warn("Device {} not found in database, ignoring register", deviceId);
            return;
        }

        // 注册仅依赖 topic 中 deviceId，payload 解析失败不应阻断激活。
        try {
            JSONObject json = JSON.parseObject(payload);
            log.debug("Register payload for device {}: {}", deviceId, json);
        } catch (Exception ex) {
            log.warn("Register payload parse failed for device {}, continue activation. payload={}", deviceId, payload);
        }

        // 如果设备尚未激活，则激活
        if (!device.getIsActive()) {
            device.setIsActive(true);
            device.setActivationTime(new Date());
        }
        // 更新在线状态和最后在线时间
        device.setStatus(1);
        device.setLastSeen(new Date());
        deviceMapper.updateById(device);
        log.info("Device {} registered/activated", deviceId);
    }

    @Override
    @Transactional
    public void handleStatus(String deviceId, String payload) {
        int status = resolveStatus(payload);
        updateDeviceStatus(deviceId, status);
    }

    private int resolveStatus(String payload) {
        try {
            JSONObject json = JSON.parseObject(payload);
            Integer status = json.getInteger("status");
            if (status != null) {
                return status == 1 ? 1 : 0;
            }

            Boolean online = json.getBoolean("online");
            if (online != null) {
                return online ? 1 : 0;
            }
        } catch (Exception ex) {
            log.warn("Status payload is not JSON, fallback to raw parsing. payload={}", payload);
        }

        String normalized = payload == null ? "" : payload.trim().toLowerCase();
        if ("1".equals(normalized) || "online".equals(normalized) || "true".equals(normalized)) {
            return 1;
        }
        if ("0".equals(normalized) || "offline".equals(normalized) || "false".equals(normalized)) {
            return 0;
        }

        log.warn("Unknown status payload format, default to online heartbeat. payload={}", payload);
        return 1;
    }

    @Override
    @Transactional
    public void updateDeviceStatus(String deviceId, int status) {
        Device device = getByDeviceId(deviceId);
        if (device != null) {
            device.setStatus(status);
            if (status == 1) {
                device.setLastSeen(new Date());
            }
            deviceMapper.updateById(device);
            log.info("Device {} status updated to {}", deviceId, status);
        }
    }

    @Override
    public List<Device> getAllActiveDevices() {
        LambdaQueryWrapper<Device> wrapper = new LambdaQueryWrapper<>();
        wrapper.eq(Device::getIsActive, true);
        return deviceMapper.selectList(wrapper);
    }

    private Device getDeviceAndCheckOwner(String deviceId, Long userId) {
        Device device = getByDeviceId(deviceId);
        if (device == null) throw new BusinessException("设备不存在");
        if (!Objects.equals(device.getUserId(), userId)) throw new BusinessException("无权操作此设备");
        return device;
    }

    private DeviceResponse convertToResponse(Device device) {
        DeviceResponse resp = new DeviceResponse();
        resp.setDeviceId(device.getDeviceId());
        resp.setDeviceName(device.getDeviceName());
        resp.setDescription(device.getDescription());
        resp.setBatteryLevel(device.getBatteryLevel());
        resp.setStatus(device.getStatus());
        resp.setIsActive(device.getIsActive());
        resp.setLastSeen(device.getLastSeen());
        resp.setCreateTime(device.getCreateTime());
        if (device.getSensors() != null) {
            resp.setSensors(JSON.parseArray(device.getSensors(), String.class));
        }
        if (device.getActuators() != null) {
            resp.setActuators(JSON.parseArray(device.getActuators(), String.class));
        }
        return resp;
    }
}