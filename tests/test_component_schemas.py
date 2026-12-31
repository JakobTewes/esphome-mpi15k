import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent))

from components.mpi15k import const  # noqa: E402


def test_interval_defaults_are_documented_as_expected():
    assert const.DEFAULT_LIVE_UPDATE_INTERVAL == "10s"
    assert const.DEFAULT_CONFIGURATION_UPDATE_INTERVAL == "15min"
    assert const.DEFAULT_ENERGY_UPDATE_INTERVAL == "5min"


def test_pi17_command_catalog_contains_version_one_commands():
    assert const.COMMAND_GS in const.QUERY_COMMANDS
    assert const.COMMAND_BATS in const.QUERY_COMMANDS
    assert const.DATE_ENERGY_COMMANDS == (
        const.COMMAND_ED,
        const.COMMAND_EM,
        const.COMMAND_EY,
    )
