package com.environment.backend.service;

import com.environment.backend.dto.request.CreateDeviceRequest;
import com.environment.backend.dto.request.UpdateDeviceRequest;
import com.environment.backend.dto.response.DeviceResponse;
import com.environment.backend.entity.Device;

import java.util.List;

public interface DeviceService {
    List<DeviceResponse> getUserDevices(Long userId);
    DeviceResponse createDevice(CreateDeviceRequest request, Long userId);
    DeviceResponse updateDevice(String deviceId, UpdateDeviceRequest request, Long userId);
    void deleteDevice(String deviceId, Long userId);
    Device getByDeviceId(String deviceId);
    void handleRegister(String deviceId, String payload);
    void handleStatus(String deviceId, String payload);
    void updateDeviceStatus(String deviceId, int status);
    List<Device> getAllActiveDevices();
}