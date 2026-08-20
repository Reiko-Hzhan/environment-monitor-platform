package com.environment.backend.dto.response;

import lombok.Data;
import java.util.Date;
import java.util.List;

@Data
public class DeviceResponse {
    private String deviceId;
    private String deviceName;
    private String description;
    private Integer batteryLevel;
    private Integer status;          // 0离线 1在线
    private Boolean isActive;
    private Date lastSeen;
    private Date createTime;
    private List<String> sensors;     // 传感器列表
    private List<String> actuators;   // 执行器列表
}