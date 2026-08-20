package com.environment.backend.dto.response;

import lombok.Data;

import java.math.BigDecimal;
import java.util.Date;

@Data
public class EnvironmentDataPointResponse {
    private String deviceId;
    private Date collectTime;
    private BigDecimal airTemperature;
    private BigDecimal airHumidity;
    private Integer co2;
    private Integer airQuality;
    private BigDecimal lightIntensity;
    private BigDecimal smoke;
    private Integer flame;
    private BigDecimal soilTemperature;
    private BigDecimal soilHumidity;
    private BigDecimal soilPh;
    private BigDecimal soilNitrogen;
    private BigDecimal soilPhosphorus;
    private BigDecimal soilPotassium;
}

