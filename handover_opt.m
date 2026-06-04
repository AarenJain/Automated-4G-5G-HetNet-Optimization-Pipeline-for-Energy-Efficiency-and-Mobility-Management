% NDO Mobility Management - Multi-Objective Parameter Tuning Script
% Optimizes Event A3 parameters: Hysteresis Offset vs Time-To-Trigger (TTT)

clear; clc;

% Grid Search Matrices initialization 
Hysteresis_Range = 0.5:0.5:5.0;  % dB units
TTT_Range = [0, 40, 64, 80, 100, 128, 256, 512]; % ms frames (3GPP TS 36.331)

% Optimization cost weight variables
w_pingpong = 0.60; 
w_rlf = 0.40;

best_cost = Inf;
optimal_hysteresis = 0;
optimal_ttt = 0;

for h = 1:length(Hysteresis_Range)
    for t = 1:length(TTT_Range)
        current_h = Hysteresis_Range(h);
        current_t = TTT_Range(t);
        
        % Mathematical penalty model: low values trigger higher ping-pongs, high values trigger high drops
        simulated_ping_pong_rate = (15 / (current_h + 0.2)) * (200 / (current_t + 10));
        simulated_rlf_rate = (0.5 * current_h) + (0.02 * current_t);
        
        % Joint Objective Loss function execution
        total_cost = (w_pingpong * simulated_ping_pong_rate) + (w_rlf * simulated_rlf_rate);
        
        if total_cost < best_cost
            best_cost = total_cost;
            optimal_hysteresis = current_h;
            optimal_ttt = current_t;
        end
    end
end

fprintf('*** Optimization Algorithm Results ***\n');
fprintf('Target Optimal Event A3 Hysteresis Offset: %.2f dB\n', optimal_hysteresis);
fprintf('Target Optimal Time-To-Trigger (TTT): %d ms\n', optimal_ttt);
