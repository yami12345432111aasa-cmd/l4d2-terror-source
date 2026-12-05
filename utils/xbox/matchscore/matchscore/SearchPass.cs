using System;
using System.Collections.Generic;
using System.Text;

namespace MatchScore
{
    class SearchPass
    {
        bool mbDifficultyCheck;
        bool mbExpCheck;
        bool mbLanguageCheck;
        bool mbMapCheck;
        bool mbPartyCheck;
        bool mbSkillCheck;
        bool mbTeamSelectCheck;
        bool mbVersionCheck;

        int mExperienceRange;
        int mSkillRange;

        public bool DifficultyCheck
        {
            get
            {
                return mbDifficultyCheck;
            }
            set
            {
                mbDifficultyCheck = value;
            }
        }

        public bool ExpCheck
        {
            get
            {
                return mbExpCheck;
            }
            set
            {
                mbExpCheck = value;
            }
        }

        public bool LanguageCheck
        {
            get
            {
                return mbLanguageCheck;
            }
            set
            {
                mbLanguageCheck = value;
            }
        }

        public bool MapCheck
        {
            get
            {
                return mbMapCheck;
            }
            set
            {
                mbMapCheck = value;
            }
        }

        public bool PartyCheck
        {
            get
            {
                return mbPartyCheck;
            }
            set
            {
                mbPartyCheck = value;
            }
        }

        public bool SkillCheck
        {
            get
            {
                return mbSkillCheck;
            }
            set
            {
                mbSkillCheck = value;
            }
        }

        public bool TeamSelectCheck
        {
            get
            {
                return mbTeamSelectCheck;
            }
            set
            {
                mbTeamSelectCheck = value;
            }
        }

        public bool VersionCheck
        {
            get
            {
                return mbVersionCheck;
            }
            set
            {
                mbVersionCheck = value;
            }
        }

        public int ExperienceRange
        {
            get
            {
                return mExperienceRange;
            }
            set
            {
                mExperienceRange = value;
            }
        }

        public int SkillRange
        {
            get
            {
                return mSkillRange;
            }
            set
            {
                mSkillRange = value;
            }
        }

    }
}
