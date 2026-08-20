package com.environment.backend.dto.response;

import lombok.Data;

import java.util.Date;
import java.util.List;
import java.util.Map;

@Data
public class EnvironmentDashboardResponse {
    private DeviceResponse device;
    private String range;
    private Date startTime;
    private Date endTime;
    private List<EnvironmentDataPointResponse> curveData;
    private Map<String, ParameterStat> stats;
}

