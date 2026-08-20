package com.environment.backend.service;

import com.environment.backend.entity.AiAdvice;
import java.util.List;

public interface AiAdviceService {
    void saveAdvice(Long userId, String deviceId, String advice);
    AiAdvice saveAdviceWithEntity(Long userId, String deviceId, String advice);
    List<AiAdvice> getUserAdvices(Long userId, String deviceId);
    AiAdvice getUserAdviceById(Long userId, Long adviceId);
    String generateAdviceForDevice(String deviceId, Long userId);  // 新增：为指定设备生成建议
}