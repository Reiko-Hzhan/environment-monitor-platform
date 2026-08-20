package com.environment.backend.controller;

import com.environment.backend.constant.Constants;
import com.environment.backend.dto.request.CreateDeviceRequest;
import com.environment.backend.dto.request.UpdateDeviceRequest;
import com.environment.backend.dto.response.DeviceResponse;
import com.environment.backend.dto.response.Result;
import com.environment.backend.service.DeviceService;
import com.environment.backend.util.UserContextHolder;
import lombok.RequiredArgsConstructor;
import org.springframework.web.bind.annotation.*;

import jakarta.validation.Valid;
import java.util.List;
import java.util.Map;

@RestController
@RequestMapping("/api/device")
@RequiredArgsConstructor
public class DeviceController {

    private final DeviceService deviceService;

    @GetMapping("/list")
    public Result<List<DeviceResponse>> listDevices() {
        Long userId = UserContextHolder.getUserId();
        List<DeviceResponse> list = deviceService.getUserDevices(userId);
        return Result.success(list);
    }

    @PostMapping("/create")
    public Result<DeviceResponse> createDevice(@Valid @RequestBody CreateDeviceRequest request) {
        Long userId = UserContextHolder.getUserId();
        DeviceResponse response = deviceService.createDevice(request, userId);
        return Result.success(response);
    }

    @PutMapping("/{deviceId}")
    public Result<DeviceResponse> updateDevice(@PathVariable String deviceId,
                                               @Valid @RequestBody UpdateDeviceRequest request) {
        Long userId = UserContextHolder.getUserId();
        DeviceResponse response = deviceService.updateDevice(deviceId, request, userId);
        return Result.success(response);
    }

    @DeleteMapping("/{deviceId}")
    public Result<?> deleteDevice(@PathVariable String deviceId) {
        Long userId = UserContextHolder.getUserId();
        deviceService.deleteDevice(deviceId, userId);
        return Result.success();
    }

    @GetMapping("/capabilities")
    public Result<Map<String, List<String>>> getCapabilities() {
        return Result.success(Constants.CAPABILITIES);
    }
}