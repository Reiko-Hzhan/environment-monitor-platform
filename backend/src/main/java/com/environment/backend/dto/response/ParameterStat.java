package com.environment.backend.dto.response;

import lombok.Data;

import java.math.BigDecimal;

@Data
public class ParameterStat {
    private BigDecimal average;
    private BigDecimal max;
    private BigDecimal min;
}

