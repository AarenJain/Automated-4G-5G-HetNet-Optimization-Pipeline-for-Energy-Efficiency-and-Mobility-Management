import pandas as pd
import numpy as np
import os

class NdoTraceParser:
    def __init__(self, trace_dir: str):
        self.trace_dir = trace_dir

    def parse_phy_stats(self, filename: str) -> pd.DataFrame:
        """Parses Raw NS-3 DlRsrpSinrStats traces into cleaned DataFrames."""
        path = os.path.join(self.trace_dir, filename)
        if not os.path.exists(path):
            raise FileNotFoundError(f"Target KPI file {filename} missing.")

        # Standard headers mapped out of ns-3 documentation formats
        headers = ['time', 'cellId', 'IMSI', 'rsrp', 'sinr', 'componentCarrierId']
        df = pd.read_csv(path, sep='\t', skiprows=1, names=headers)
        
        # Linear conversion from raw measurements to dB
        df['sinr_db'] = 10 * np.log10(df['sinr'])
        return df

    def calculate_cell_edge_kpis(self, df: pd.DataFrame) -> dict:
        """Extracts systemic structural KPI targets for evaluation."""
        metrics = {
            "mean_sinr": df['sinr_db'].mean(),
            "cell_edge_sinr_10th_percentile": df['sinr_db'].quantile(0.10),
            "critical_coverage_samples_pct": (df['sinr_db'] < 3.0).mean() * 100
        }
        return metrics

if __name__ == "__main__":
    # Internal validation test
    parser = NdoTraceParser(trace_dir=".")
    print("NDO Data Parsing Pipeline engine initialized successfully.")
