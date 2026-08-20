package com.environment.backend.dto.request;

import lombok.Data;
import java.util.List;

@Data
public class UpdateDeviceRequest {
    private String deviceName;
    private String description;
    private Integer batteryLevel;
    private List<String> sensors;
    private List<String> actuators;
}