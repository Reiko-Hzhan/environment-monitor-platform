package com.environment.backend.dto.request;

import jakarta.validation.constraints.NotBlank;
import jakarta.validation.constraints.NotEmpty;
import lombok.Data;
import java.util.List;

@Data
public class CreateDeviceRequest {
    @NotBlank
    private String deviceName;
    private String description;
    private Integer batteryLevel;      // 设备电量（0-100，可空）
    @NotEmpty
    private List<String> sensors;      // 传感器列表
    private List<String> actuators;    // 执行器列表
}