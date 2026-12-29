library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity pulsegen_core_new is
    Port (
        clk          : in  STD_LOGIC;
        rst_n        : in  STD_LOGIC;
        start_pulse  : in  STD_LOGIC;
        stop_req     : in  STD_LOGIC;
        width_cycles : in  STD_LOGIC_VECTOR(31 downto 0);
        gap_cycles   : in  STD_LOGIC_VECTOR(31 downto 0);
        num_pulses   : in  STD_LOGIC_VECTOR(31 downto 0);
        pulse_out    : out STD_LOGIC;
        busy         : out STD_LOGIC;
        done         : out STD_LOGIC;
        cnt_out      : out STD_LOGIC_VECTOR(31 downto 0)
    );
end pulsegen_core_new;

architecture Behavioral of pulsegen_core_new is
    type state_type is (S_IDLE, S_HIGH, S_GAP, S_DONE);
    signal state     : state_type := S_IDLE;
    signal time_cnt  : unsigned(31 downto 0) := (others => '0');
    signal pulse_cnt : unsigned(31 downto 0) := (others => '0');
    signal width_lat : unsigned(31 downto 0) := (others => '0');
    signal gap_lat   : unsigned(31 downto 0) := (others => '0');
    signal num_lat   : unsigned(31 downto 0) := (others => '0');
    signal done_reg  : std_logic := '0';
    signal pulse_reg : std_logic := '0';
begin
    pulse_out <= pulse_reg;
    done      <= done_reg;
    cnt_out   <= std_logic_vector(pulse_cnt);
    busy      <= '1' when (state = S_HIGH or state = S_GAP) else '0';

    process(clk)
        variable w_val : unsigned(31 downto 0);
        variable g_val : unsigned(31 downto 0);
    begin
        if rising_edge(clk) then
            if rst_n = '0' then
                state     <= S_IDLE;
                time_cnt  <= (others => '0');
                pulse_cnt <= (others => '0');
                width_lat <= (others => '0');
                gap_lat   <= (others => '0');
                num_lat   <= (others => '0');
                done_reg  <= '0';
                pulse_reg <= '0';
            elsif stop_req = '1' then
                state     <= S_IDLE;
                time_cnt  <= (others => '0');
                pulse_reg <= '0';
                done_reg  <= '0';
            else
                case state is
                    when S_IDLE =>
                        pulse_reg <= '0';
                        if start_pulse = '1' then
                            done_reg <= '0';
                            if unsigned(num_pulses) > 0 then
                                if unsigned(width_cycles) = 0 then w_val := to_unsigned(1, 32); else w_val := unsigned(width_cycles); end if;
                                if unsigned(gap_cycles)   = 0 then g_val := to_unsigned(1, 32); else g_val := unsigned(gap_cycles);   end if;
                                width_lat <= w_val;
                                gap_lat   <= g_val;
                                num_lat   <= unsigned(num_pulses);
                                time_cnt  <= (others => '0');
                                pulse_cnt <= (others => '0');
                                pulse_reg <= '1';
                                state     <= S_HIGH;
                            else
                                pulse_cnt <= (others => '0');
                                done_reg  <= '1';
                                state     <= S_DONE;
                            end if;
                        end if;

                    when S_HIGH =>
                        pulse_reg <= '1';
                        if time_cnt >= width_lat - 1 then
                            time_cnt  <= (others => '0');
                            pulse_cnt <= pulse_cnt + 1;
                            pulse_reg <= '0';
                            if (pulse_cnt + 1) >= num_lat then
                                state <= S_DONE;
                            else
                                state <= S_GAP;
                            end if;
                        else
                            time_cnt <= time_cnt + 1;
                        end if;

                    when S_GAP =>
                        pulse_reg <= '0';
                        if time_cnt >= gap_lat - 1 then
                            time_cnt  <= (others => '0');
                            pulse_reg <= '1';
                            state     <= S_HIGH;
                        else
                            time_cnt <= time_cnt + 1;
                        end if;

                    when S_DONE =>
                        pulse_reg <= '0';
                        done_reg  <= '1';
                        if start_pulse = '1' then
                            state <= S_IDLE;
                        end if;
                end case;
            end if;
        end if;
    end process;
end Behavioral;