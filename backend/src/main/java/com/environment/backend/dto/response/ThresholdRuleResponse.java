package com.environment.backend.dto.response;

import lombok.Data;

import java.math.BigDecimal;
import java.util.Date;

@Data
public class ThresholdRuleResponse {
    private Long id;
    private String deviceId;
    private String sensorKey;
    private String operator;
    private BigDecimal thresholdValue;
    private String commandType;
    private String commandValue;
    private String targetBoard;
    private Boolean enabled;
    private Integer cooldownSeconds;
    private Date lastTriggeredAt;
    private Date createTime;
    private Date updateTime;
}

