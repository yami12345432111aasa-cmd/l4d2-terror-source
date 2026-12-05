namespace MatchScore
{
    partial class Form1
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.menuStrip1 = new System.Windows.Forms.MenuStrip();
            this.fileToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.loadToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.saveToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.saveAsToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.exportToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.ScoreList = new System.Windows.Forms.ListView();
            this.TeamLayout = new System.Windows.Forms.ColumnHeader();
            this.Party1Score = new System.Windows.Forms.ColumnHeader();
            this.Party2Score = new System.Windows.Forms.ColumnHeader();
            this.Party3Score = new System.Windows.Forms.ColumnHeader();
            this.Party4Score = new System.Windows.Forms.ColumnHeader();
            this.Party5Score = new System.Windows.Forms.ColumnHeader();
            this.Party6Score = new System.Windows.Forms.ColumnHeader();
            this.Party7Score = new System.Windows.Forms.ColumnHeader();
            this.VersionLable = new System.Windows.Forms.Label();
            this.label2 = new System.Windows.Forms.Label();
            this.label3 = new System.Windows.Forms.Label();
            this.label4 = new System.Windows.Forms.Label();
            this.label5 = new System.Windows.Forms.Label();
            this.label6 = new System.Windows.Forms.Label();
            this.label7 = new System.Windows.Forms.Label();
            this.label8 = new System.Windows.Forms.Label();
            this.label9 = new System.Windows.Forms.Label();
            this.label10 = new System.Windows.Forms.Label();
            this.label11 = new System.Windows.Forms.Label();
            this.label12 = new System.Windows.Forms.Label();
            this.ScoreTeam1 = new System.Windows.Forms.TextBox();
            this.ScoreTeam11 = new System.Windows.Forms.TextBox();
            this.ScoreTeam2 = new System.Windows.Forms.TextBox();
            this.ScoreTeam111 = new System.Windows.Forms.TextBox();
            this.ScoreTeam21 = new System.Windows.Forms.TextBox();
            this.ScoreTeam3 = new System.Windows.Forms.TextBox();
            this.ScoreTeam1111 = new System.Windows.Forms.TextBox();
            this.ScoreTeam211 = new System.Windows.Forms.TextBox();
            this.ScoreTeam22 = new System.Windows.Forms.TextBox();
            this.ScoreTeam31 = new System.Windows.Forms.TextBox();
            this.ScoreTeam4 = new System.Windows.Forms.TextBox();
            this.ComputeScore = new System.Windows.Forms.Button();
            this.ScoreTeam0 = new System.Windows.Forms.TextBox();
            this.label1 = new System.Windows.Forms.Label();
            this.tabControl1 = new System.Windows.Forms.TabControl();
            this.tabPage1 = new System.Windows.Forms.TabPage();
            this.tabPage2 = new System.Windows.Forms.TabPage();
            this.SearchPassList = new System.Windows.Forms.ListBox();
            this.NewSearchPass = new System.Windows.Forms.Button();
            this.DeleteSearchPass = new System.Windows.Forms.Button();
            this.MoveUpSearchPass = new System.Windows.Forms.Button();
            this.MoveDownSearchPass = new System.Windows.Forms.Button();
            this.label21 = new System.Windows.Forms.Label();
            this.lable = new System.Windows.Forms.Label();
            this.DifficultyPassCheck = new System.Windows.Forms.CheckBox();
            this.ExpPassCheck = new System.Windows.Forms.CheckBox();
            this.LanguagePassCheck = new System.Windows.Forms.CheckBox();
            this.MapPassCheck = new System.Windows.Forms.CheckBox();
            this.PartyScorePassCheck = new System.Windows.Forms.CheckBox();
            this.SkillPassCheck = new System.Windows.Forms.CheckBox();
            this.TeamSelectPassCheck = new System.Windows.Forms.CheckBox();
            this.VersionPassCheck = new System.Windows.Forms.CheckBox();
            this.ExpRangePassEdit = new System.Windows.Forms.TextBox();
            this.SkillRangePassEdit = new System.Windows.Forms.TextBox();
            this.menuStrip1.SuspendLayout();
            this.tabControl1.SuspendLayout();
            this.tabPage1.SuspendLayout();
            this.tabPage2.SuspendLayout();
            this.SuspendLayout();
            // 
            // menuStrip1
            // 
            this.menuStrip1.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.fileToolStripMenuItem});
            this.menuStrip1.Location = new System.Drawing.Point(0, 0);
            this.menuStrip1.Name = "menuStrip1";
            this.menuStrip1.Size = new System.Drawing.Size(1174, 24);
            this.menuStrip1.TabIndex = 1;
            this.menuStrip1.Text = "menuStrip1";
            // 
            // fileToolStripMenuItem
            // 
            this.fileToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.loadToolStripMenuItem,
            this.saveToolStripMenuItem,
            this.saveAsToolStripMenuItem,
            this.exportToolStripMenuItem});
            this.fileToolStripMenuItem.Name = "fileToolStripMenuItem";
            this.fileToolStripMenuItem.Size = new System.Drawing.Size(35, 20);
            this.fileToolStripMenuItem.Text = "&File";
            // 
            // loadToolStripMenuItem
            // 
            this.loadToolStripMenuItem.Name = "loadToolStripMenuItem";
            this.loadToolStripMenuItem.Size = new System.Drawing.Size(124, 22);
            this.loadToolStripMenuItem.Text = "&Load";
            this.loadToolStripMenuItem.Click += new System.EventHandler(this.loadToolStripMenuItem_Click);
            // 
            // saveToolStripMenuItem
            // 
            this.saveToolStripMenuItem.Name = "saveToolStripMenuItem";
            this.saveToolStripMenuItem.Size = new System.Drawing.Size(124, 22);
            this.saveToolStripMenuItem.Text = "&Save";
            this.saveToolStripMenuItem.Click += new System.EventHandler(this.saveToolStripMenuItem_Click);
            // 
            // saveAsToolStripMenuItem
            // 
            this.saveAsToolStripMenuItem.Name = "saveAsToolStripMenuItem";
            this.saveAsToolStripMenuItem.Size = new System.Drawing.Size(124, 22);
            this.saveAsToolStripMenuItem.Text = "Save As";
            this.saveAsToolStripMenuItem.Click += new System.EventHandler(this.saveAsToolStripMenuItem_Click);
            // 
            // exportToolStripMenuItem
            // 
            this.exportToolStripMenuItem.Name = "exportToolStripMenuItem";
            this.exportToolStripMenuItem.Size = new System.Drawing.Size(124, 22);
            this.exportToolStripMenuItem.Text = "Export";
            this.exportToolStripMenuItem.Click += new System.EventHandler(this.exportToolStripMenuItem_Click);
            // 
            // ScoreList
            // 
            this.ScoreList.Columns.AddRange(new System.Windows.Forms.ColumnHeader[] {
            this.TeamLayout,
            this.Party1Score,
            this.Party2Score,
            this.Party3Score,
            this.Party4Score,
            this.Party5Score,
            this.Party6Score,
            this.Party7Score});
            this.ScoreList.Cursor = System.Windows.Forms.Cursors.Default;
            this.ScoreList.GridLines = true;
            this.ScoreList.Location = new System.Drawing.Point(209, 41);
            this.ScoreList.Name = "ScoreList";
            this.ScoreList.Size = new System.Drawing.Size(776, 662);
            this.ScoreList.TabIndex = 2;
            this.ScoreList.UseCompatibleStateImageBehavior = false;
            this.ScoreList.View = System.Windows.Forms.View.Details;
            // 
            // TeamLayout
            // 
            this.TeamLayout.Text = "TeamLayout";
            this.TeamLayout.Width = 120;
            // 
            // Party1Score
            // 
            this.Party1Score.Text = "Party 1";
            // 
            // Party2Score
            // 
            this.Party2Score.Text = "Party 2";
            // 
            // Party3Score
            // 
            this.Party3Score.Text = "Party 3";
            // 
            // Party4Score
            // 
            this.Party4Score.Text = "Party 4";
            // 
            // Party5Score
            // 
            this.Party5Score.Text = "Party 5";
            // 
            // Party6Score
            // 
            this.Party6Score.Text = "Party 6";
            // 
            // Party7Score
            // 
            this.Party7Score.Text = "Party 7";
            // 
            // VersionLable
            // 
            this.VersionLable.AutoSize = true;
            this.VersionLable.Location = new System.Drawing.Point(6, 3);
            this.VersionLable.Name = "VersionLable";
            this.VersionLable.Size = new System.Drawing.Size(42, 13);
            this.VersionLable.TabIndex = 3;
            this.VersionLable.Text = "Version";
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(6, 88);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(43, 13);
            this.label2.TabIndex = 4;
            this.label2.Text = "Team 1";
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(6, 114);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(52, 13);
            this.label3.TabIndex = 5;
            this.label3.Text = "Team 1 1";
            // 
            // label4
            // 
            this.label4.AutoSize = true;
            this.label4.Location = new System.Drawing.Point(6, 140);
            this.label4.Name = "label4";
            this.label4.Size = new System.Drawing.Size(43, 13);
            this.label4.TabIndex = 6;
            this.label4.Text = "Team 2";
            // 
            // label5
            // 
            this.label5.AutoSize = true;
            this.label5.Location = new System.Drawing.Point(6, 166);
            this.label5.Name = "label5";
            this.label5.Size = new System.Drawing.Size(61, 13);
            this.label5.TabIndex = 7;
            this.label5.Text = "Team 1 1 1";
            // 
            // label6
            // 
            this.label6.AutoSize = true;
            this.label6.Location = new System.Drawing.Point(6, 192);
            this.label6.Name = "label6";
            this.label6.Size = new System.Drawing.Size(49, 13);
            this.label6.TabIndex = 8;
            this.label6.Text = "Team 21";
            // 
            // label7
            // 
            this.label7.AutoSize = true;
            this.label7.Location = new System.Drawing.Point(6, 218);
            this.label7.Name = "label7";
            this.label7.Size = new System.Drawing.Size(43, 13);
            this.label7.TabIndex = 9;
            this.label7.Text = "Team 3";
            // 
            // label8
            // 
            this.label8.AutoSize = true;
            this.label8.Location = new System.Drawing.Point(6, 244);
            this.label8.Name = "label8";
            this.label8.Size = new System.Drawing.Size(70, 13);
            this.label8.TabIndex = 10;
            this.label8.Text = "Team 1 1 1 1";
            // 
            // label9
            // 
            this.label9.AutoSize = true;
            this.label9.Location = new System.Drawing.Point(6, 270);
            this.label9.Name = "label9";
            this.label9.Size = new System.Drawing.Size(55, 13);
            this.label9.TabIndex = 11;
            this.label9.Text = "Team 211";
            // 
            // label10
            // 
            this.label10.AutoSize = true;
            this.label10.Location = new System.Drawing.Point(6, 296);
            this.label10.Name = "label10";
            this.label10.Size = new System.Drawing.Size(52, 13);
            this.label10.TabIndex = 12;
            this.label10.Text = "Team 2 2";
            // 
            // label11
            // 
            this.label11.AutoSize = true;
            this.label11.Location = new System.Drawing.Point(6, 322);
            this.label11.Name = "label11";
            this.label11.Size = new System.Drawing.Size(49, 13);
            this.label11.TabIndex = 13;
            this.label11.Text = "Team 31";
            // 
            // label12
            // 
            this.label12.AutoSize = true;
            this.label12.Location = new System.Drawing.Point(6, 348);
            this.label12.Name = "label12";
            this.label12.Size = new System.Drawing.Size(43, 13);
            this.label12.TabIndex = 14;
            this.label12.Text = "Team 4";
            // 
            // ScoreTeam1
            // 
            this.ScoreTeam1.Location = new System.Drawing.Point(78, 85);
            this.ScoreTeam1.Name = "ScoreTeam1";
            this.ScoreTeam1.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam1.TabIndex = 15;
            this.ScoreTeam1.TextChanged += new System.EventHandler(this.ScoreTeam1_TextChanged);
            // 
            // ScoreTeam11
            // 
            this.ScoreTeam11.Location = new System.Drawing.Point(78, 111);
            this.ScoreTeam11.Name = "ScoreTeam11";
            this.ScoreTeam11.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam11.TabIndex = 16;
            this.ScoreTeam11.TextChanged += new System.EventHandler(this.ScoreTeam11_TextChanged);
            // 
            // ScoreTeam2
            // 
            this.ScoreTeam2.Location = new System.Drawing.Point(78, 137);
            this.ScoreTeam2.Name = "ScoreTeam2";
            this.ScoreTeam2.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam2.TabIndex = 17;
            this.ScoreTeam2.TextChanged += new System.EventHandler(this.ScoreTeam2_TextChanged);
            // 
            // ScoreTeam111
            // 
            this.ScoreTeam111.Location = new System.Drawing.Point(78, 163);
            this.ScoreTeam111.Name = "ScoreTeam111";
            this.ScoreTeam111.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam111.TabIndex = 18;
            this.ScoreTeam111.TextChanged += new System.EventHandler(this.ScoreTeam111_TextChanged);
            // 
            // ScoreTeam21
            // 
            this.ScoreTeam21.Location = new System.Drawing.Point(78, 189);
            this.ScoreTeam21.Name = "ScoreTeam21";
            this.ScoreTeam21.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam21.TabIndex = 19;
            this.ScoreTeam21.TextChanged += new System.EventHandler(this.ScoreTeam21_TextChanged);
            // 
            // ScoreTeam3
            // 
            this.ScoreTeam3.Location = new System.Drawing.Point(78, 215);
            this.ScoreTeam3.Name = "ScoreTeam3";
            this.ScoreTeam3.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam3.TabIndex = 20;
            this.ScoreTeam3.TextChanged += new System.EventHandler(this.ScoreTeam3_TextChanged);
            // 
            // ScoreTeam1111
            // 
            this.ScoreTeam1111.Location = new System.Drawing.Point(78, 241);
            this.ScoreTeam1111.Name = "ScoreTeam1111";
            this.ScoreTeam1111.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam1111.TabIndex = 21;
            this.ScoreTeam1111.TextChanged += new System.EventHandler(this.ScoreTeam1111_TextChanged);
            // 
            // ScoreTeam211
            // 
            this.ScoreTeam211.Location = new System.Drawing.Point(78, 267);
            this.ScoreTeam211.Name = "ScoreTeam211";
            this.ScoreTeam211.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam211.TabIndex = 22;
            this.ScoreTeam211.TextChanged += new System.EventHandler(this.ScoreTeam211_TextChanged);
            // 
            // ScoreTeam22
            // 
            this.ScoreTeam22.Location = new System.Drawing.Point(78, 293);
            this.ScoreTeam22.Name = "ScoreTeam22";
            this.ScoreTeam22.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam22.TabIndex = 23;
            this.ScoreTeam22.TextChanged += new System.EventHandler(this.ScoreTeam22_TextChanged);
            // 
            // ScoreTeam31
            // 
            this.ScoreTeam31.Location = new System.Drawing.Point(78, 319);
            this.ScoreTeam31.Name = "ScoreTeam31";
            this.ScoreTeam31.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam31.TabIndex = 24;
            this.ScoreTeam31.TextChanged += new System.EventHandler(this.ScoreTeam31_TextChanged);
            // 
            // ScoreTeam4
            // 
            this.ScoreTeam4.Location = new System.Drawing.Point(78, 345);
            this.ScoreTeam4.Name = "ScoreTeam4";
            this.ScoreTeam4.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam4.TabIndex = 25;
            this.ScoreTeam4.TextChanged += new System.EventHandler(this.ScoreTeam4_TextChanged);
            // 
            // ComputeScore
            // 
            this.ComputeScore.Location = new System.Drawing.Point(39, 450);
            this.ComputeScore.Name = "ComputeScore";
            this.ComputeScore.Size = new System.Drawing.Size(114, 23);
            this.ComputeScore.TabIndex = 26;
            this.ComputeScore.Text = "Compute Score";
            this.ComputeScore.UseVisualStyleBackColor = true;
            this.ComputeScore.Click += new System.EventHandler(this.ComputeScore_Click);
            // 
            // ScoreTeam0
            // 
            this.ScoreTeam0.Location = new System.Drawing.Point(78, 59);
            this.ScoreTeam0.Name = "ScoreTeam0";
            this.ScoreTeam0.Size = new System.Drawing.Size(112, 20);
            this.ScoreTeam0.TabIndex = 27;
            this.ScoreTeam0.TextChanged += new System.EventHandler(this.ScoreTeam0_TextChanged);
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(6, 62);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(66, 13);
            this.label1.TabIndex = 28;
            this.label1.Text = "Team Empty";
            // 
            // tabControl1
            // 
            this.tabControl1.Controls.Add(this.tabPage1);
            this.tabControl1.Controls.Add(this.tabPage2);
            this.tabControl1.Location = new System.Drawing.Point(0, 27);
            this.tabControl1.Name = "tabControl1";
            this.tabControl1.SelectedIndex = 0;
            this.tabControl1.Size = new System.Drawing.Size(998, 729);
            this.tabControl1.TabIndex = 29;
            // 
            // tabPage1
            // 
            this.tabPage1.Controls.Add(this.ScoreList);
            this.tabPage1.Controls.Add(this.label1);
            this.tabPage1.Controls.Add(this.VersionLable);
            this.tabPage1.Controls.Add(this.ScoreTeam0);
            this.tabPage1.Controls.Add(this.label2);
            this.tabPage1.Controls.Add(this.ComputeScore);
            this.tabPage1.Controls.Add(this.label3);
            this.tabPage1.Controls.Add(this.ScoreTeam4);
            this.tabPage1.Controls.Add(this.label4);
            this.tabPage1.Controls.Add(this.ScoreTeam31);
            this.tabPage1.Controls.Add(this.label5);
            this.tabPage1.Controls.Add(this.ScoreTeam22);
            this.tabPage1.Controls.Add(this.label6);
            this.tabPage1.Controls.Add(this.ScoreTeam211);
            this.tabPage1.Controls.Add(this.label7);
            this.tabPage1.Controls.Add(this.ScoreTeam1111);
            this.tabPage1.Controls.Add(this.label8);
            this.tabPage1.Controls.Add(this.ScoreTeam3);
            this.tabPage1.Controls.Add(this.label9);
            this.tabPage1.Controls.Add(this.ScoreTeam21);
            this.tabPage1.Controls.Add(this.label10);
            this.tabPage1.Controls.Add(this.ScoreTeam111);
            this.tabPage1.Controls.Add(this.label11);
            this.tabPage1.Controls.Add(this.ScoreTeam2);
            this.tabPage1.Controls.Add(this.label12);
            this.tabPage1.Controls.Add(this.ScoreTeam11);
            this.tabPage1.Controls.Add(this.ScoreTeam1);
            this.tabPage1.Location = new System.Drawing.Point(4, 22);
            this.tabPage1.Name = "tabPage1";
            this.tabPage1.Padding = new System.Windows.Forms.Padding(3);
            this.tabPage1.Size = new System.Drawing.Size(990, 703);
            this.tabPage1.TabIndex = 0;
            this.tabPage1.Text = "Party";
            this.tabPage1.UseVisualStyleBackColor = true;
            // 
            // tabPage2
            // 
            this.tabPage2.Controls.Add(this.SkillRangePassEdit);
            this.tabPage2.Controls.Add(this.ExpRangePassEdit);
            this.tabPage2.Controls.Add(this.VersionPassCheck);
            this.tabPage2.Controls.Add(this.TeamSelectPassCheck);
            this.tabPage2.Controls.Add(this.SkillPassCheck);
            this.tabPage2.Controls.Add(this.PartyScorePassCheck);
            this.tabPage2.Controls.Add(this.MapPassCheck);
            this.tabPage2.Controls.Add(this.LanguagePassCheck);
            this.tabPage2.Controls.Add(this.ExpPassCheck);
            this.tabPage2.Controls.Add(this.DifficultyPassCheck);
            this.tabPage2.Controls.Add(this.lable);
            this.tabPage2.Controls.Add(this.label21);
            this.tabPage2.Controls.Add(this.MoveDownSearchPass);
            this.tabPage2.Controls.Add(this.MoveUpSearchPass);
            this.tabPage2.Controls.Add(this.DeleteSearchPass);
            this.tabPage2.Controls.Add(this.NewSearchPass);
            this.tabPage2.Controls.Add(this.SearchPassList);
            this.tabPage2.Location = new System.Drawing.Point(4, 22);
            this.tabPage2.Name = "tabPage2";
            this.tabPage2.Padding = new System.Windows.Forms.Padding(3);
            this.tabPage2.Size = new System.Drawing.Size(990, 703);
            this.tabPage2.TabIndex = 1;
            this.tabPage2.Text = "Search Pass";
            this.tabPage2.UseVisualStyleBackColor = true;
            // 
            // SearchPassList
            // 
            this.SearchPassList.FormattingEnabled = true;
            this.SearchPassList.Location = new System.Drawing.Point(87, 6);
            this.SearchPassList.Name = "SearchPassList";
            this.SearchPassList.Size = new System.Drawing.Size(255, 394);
            this.SearchPassList.TabIndex = 0;
            this.SearchPassList.SelectedIndexChanged += new System.EventHandler(this.SearchPassList_SelectedIndexChanged);
            // 
            // NewSearchPass
            // 
            this.NewSearchPass.Location = new System.Drawing.Point(6, 6);
            this.NewSearchPass.Name = "NewSearchPass";
            this.NewSearchPass.Size = new System.Drawing.Size(75, 23);
            this.NewSearchPass.TabIndex = 1;
            this.NewSearchPass.Text = "New";
            this.NewSearchPass.UseVisualStyleBackColor = true;
            this.NewSearchPass.Click += new System.EventHandler(this.NewSearchPass_Click);
            // 
            // DeleteSearchPass
            // 
            this.DeleteSearchPass.Location = new System.Drawing.Point(6, 35);
            this.DeleteSearchPass.Name = "DeleteSearchPass";
            this.DeleteSearchPass.Size = new System.Drawing.Size(75, 23);
            this.DeleteSearchPass.TabIndex = 2;
            this.DeleteSearchPass.Text = "Delete";
            this.DeleteSearchPass.UseVisualStyleBackColor = true;
            this.DeleteSearchPass.Click += new System.EventHandler(this.DeleteSearchPass_Click);
            // 
            // MoveUpSearchPass
            // 
            this.MoveUpSearchPass.Location = new System.Drawing.Point(6, 64);
            this.MoveUpSearchPass.Name = "MoveUpSearchPass";
            this.MoveUpSearchPass.Size = new System.Drawing.Size(75, 23);
            this.MoveUpSearchPass.TabIndex = 3;
            this.MoveUpSearchPass.Text = "Move Up";
            this.MoveUpSearchPass.UseVisualStyleBackColor = true;
            this.MoveUpSearchPass.Click += new System.EventHandler(this.MoveUpSearchPass_Click);
            // 
            // MoveDownSearchPass
            // 
            this.MoveDownSearchPass.Location = new System.Drawing.Point(6, 93);
            this.MoveDownSearchPass.Name = "MoveDownSearchPass";
            this.MoveDownSearchPass.Size = new System.Drawing.Size(75, 23);
            this.MoveDownSearchPass.TabIndex = 4;
            this.MoveDownSearchPass.Text = "Move Down";
            this.MoveDownSearchPass.UseVisualStyleBackColor = true;
            this.MoveDownSearchPass.Click += new System.EventHandler(this.MoveDownSearchPass_Click);
            // 
            // label21
            // 
            this.label21.AutoSize = true;
            this.label21.Location = new System.Drawing.Point(348, 197);
            this.label21.Name = "label21";
            this.label21.Size = new System.Drawing.Size(95, 13);
            this.label21.TabIndex = 13;
            this.label21.Text = "Experience Range";
            // 
            // lable
            // 
            this.lable.AutoSize = true;
            this.lable.Location = new System.Drawing.Point(382, 223);
            this.lable.Name = "lable";
            this.lable.Size = new System.Drawing.Size(61, 13);
            this.lable.TabIndex = 14;
            this.lable.Text = "Skill Range";
            // 
            // DifficultyPassCheck
            // 
            this.DifficultyPassCheck.AutoSize = true;
            this.DifficultyPassCheck.Location = new System.Drawing.Point(444, 10);
            this.DifficultyPassCheck.Name = "DifficultyPassCheck";
            this.DifficultyPassCheck.Size = new System.Drawing.Size(119, 17);
            this.DifficultyPassCheck.TabIndex = 15;
            this.DifficultyPassCheck.Text = "Allow Difficulty Filter";
            this.DifficultyPassCheck.UseVisualStyleBackColor = true;
            this.DifficultyPassCheck.CheckedChanged += new System.EventHandler(this.DifficultyPassCheck_CheckedChanged);
            // 
            // ExpPassCheck
            // 
            this.ExpPassCheck.AutoSize = true;
            this.ExpPassCheck.Location = new System.Drawing.Point(444, 33);
            this.ExpPassCheck.Name = "ExpPassCheck";
            this.ExpPassCheck.Size = new System.Drawing.Size(175, 17);
            this.ExpPassCheck.TabIndex = 16;
            this.ExpPassCheck.Text = "Allow Experience Filter and Sort";
            this.ExpPassCheck.UseVisualStyleBackColor = true;
            this.ExpPassCheck.CheckedChanged += new System.EventHandler(this.ExpPassCheck_CheckedChanged);
            // 
            // LanguagePassCheck
            // 
            this.LanguagePassCheck.AutoSize = true;
            this.LanguagePassCheck.Location = new System.Drawing.Point(444, 56);
            this.LanguagePassCheck.Name = "LanguagePassCheck";
            this.LanguagePassCheck.Size = new System.Drawing.Size(127, 17);
            this.LanguagePassCheck.TabIndex = 17;
            this.LanguagePassCheck.Text = "Allow Language Filter";
            this.LanguagePassCheck.UseVisualStyleBackColor = true;
            this.LanguagePassCheck.CheckedChanged += new System.EventHandler(this.LanguagePassCheck_CheckedChanged);
            // 
            // MapPassCheck
            // 
            this.MapPassCheck.AutoSize = true;
            this.MapPassCheck.Location = new System.Drawing.Point(444, 79);
            this.MapPassCheck.Name = "MapPassCheck";
            this.MapPassCheck.Size = new System.Drawing.Size(100, 17);
            this.MapPassCheck.TabIndex = 18;
            this.MapPassCheck.Text = "Allow Map Filter";
            this.MapPassCheck.UseVisualStyleBackColor = true;
            this.MapPassCheck.CheckedChanged += new System.EventHandler(this.MapPassCheck_CheckedChanged);
            // 
            // PartyScorePassCheck
            // 
            this.PartyScorePassCheck.AutoSize = true;
            this.PartyScorePassCheck.Location = new System.Drawing.Point(444, 102);
            this.PartyScorePassCheck.Name = "PartyScorePassCheck";
            this.PartyScorePassCheck.Size = new System.Drawing.Size(131, 17);
            this.PartyScorePassCheck.TabIndex = 19;
            this.PartyScorePassCheck.Text = "Allow Party Score Sort";
            this.PartyScorePassCheck.UseVisualStyleBackColor = true;
            this.PartyScorePassCheck.CheckedChanged += new System.EventHandler(this.PartyScorePassCheck_CheckedChanged);
            // 
            // SkillPassCheck
            // 
            this.SkillPassCheck.AutoSize = true;
            this.SkillPassCheck.Location = new System.Drawing.Point(444, 125);
            this.SkillPassCheck.Name = "SkillPassCheck";
            this.SkillPassCheck.Size = new System.Drawing.Size(141, 17);
            this.SkillPassCheck.TabIndex = 20;
            this.SkillPassCheck.Text = "Allow Skill Filter and Sort";
            this.SkillPassCheck.UseVisualStyleBackColor = true;
            this.SkillPassCheck.CheckedChanged += new System.EventHandler(this.SkillPassCheck_CheckedChanged);
            // 
            // TeamSelectPassCheck
            // 
            this.TeamSelectPassCheck.AutoSize = true;
            this.TeamSelectPassCheck.Location = new System.Drawing.Point(444, 148);
            this.TeamSelectPassCheck.Name = "TeamSelectPassCheck";
            this.TeamSelectPassCheck.Size = new System.Drawing.Size(139, 17);
            this.TeamSelectPassCheck.TabIndex = 21;
            this.TeamSelectPassCheck.Text = "Allow Team Select Filter";
            this.TeamSelectPassCheck.UseVisualStyleBackColor = true;
            this.TeamSelectPassCheck.CheckedChanged += new System.EventHandler(this.TeamSelectPassCheck_CheckedChanged);
            // 
            // VersionPassCheck
            // 
            this.VersionPassCheck.AutoSize = true;
            this.VersionPassCheck.Location = new System.Drawing.Point(444, 171);
            this.VersionPassCheck.Name = "VersionPassCheck";
            this.VersionPassCheck.Size = new System.Drawing.Size(123, 17);
            this.VersionPassCheck.TabIndex = 22;
            this.VersionPassCheck.Text = "Allow Version Check";
            this.VersionPassCheck.UseVisualStyleBackColor = true;
            this.VersionPassCheck.CheckedChanged += new System.EventHandler(this.VersionPassCheck_CheckedChanged);
            // 
            // ExpRangePassEdit
            // 
            this.ExpRangePassEdit.Location = new System.Drawing.Point(444, 194);
            this.ExpRangePassEdit.Name = "ExpRangePassEdit";
            this.ExpRangePassEdit.Size = new System.Drawing.Size(100, 20);
            this.ExpRangePassEdit.TabIndex = 23;
            this.ExpRangePassEdit.TextChanged += new System.EventHandler(this.ExpRangePassEdit_TextChanged);
            // 
            // SkillRangePassEdit
            // 
            this.SkillRangePassEdit.Location = new System.Drawing.Point(444, 220);
            this.SkillRangePassEdit.Name = "SkillRangePassEdit";
            this.SkillRangePassEdit.Size = new System.Drawing.Size(100, 20);
            this.SkillRangePassEdit.TabIndex = 24;
            this.SkillRangePassEdit.TextChanged += new System.EventHandler(this.SkillRangePassEdit_TextChanged);
            // 
            // Form1
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(1174, 785);
            this.Controls.Add(this.tabControl1);
            this.Controls.Add(this.menuStrip1);
            this.MainMenuStrip = this.menuStrip1;
            this.Name = "Form1";
            this.Text = "Form1";
            this.menuStrip1.ResumeLayout(false);
            this.menuStrip1.PerformLayout();
            this.tabControl1.ResumeLayout(false);
            this.tabPage1.ResumeLayout(false);
            this.tabPage1.PerformLayout();
            this.tabPage2.ResumeLayout(false);
            this.tabPage2.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.MenuStrip menuStrip1;
        private System.Windows.Forms.ToolStripMenuItem fileToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem loadToolStripMenuItem;
        private System.Windows.Forms.ToolStripMenuItem saveToolStripMenuItem;
        private System.Windows.Forms.ListView ScoreList;
        private System.Windows.Forms.ColumnHeader TeamLayout;
        private System.Windows.Forms.ColumnHeader Party1Score;
        private System.Windows.Forms.ColumnHeader Party2Score;
        private System.Windows.Forms.ColumnHeader Party3Score;
        private System.Windows.Forms.ColumnHeader Party4Score;
        private System.Windows.Forms.ColumnHeader Party5Score;
        private System.Windows.Forms.ColumnHeader Party6Score;
        private System.Windows.Forms.ColumnHeader Party7Score;
        private System.Windows.Forms.Label VersionLable;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.Label label5;
        private System.Windows.Forms.Label label6;
        private System.Windows.Forms.Label label7;
        private System.Windows.Forms.Label label8;
        private System.Windows.Forms.Label label9;
        private System.Windows.Forms.Label label10;
        private System.Windows.Forms.Label label11;
        private System.Windows.Forms.Label label12;
        private System.Windows.Forms.TextBox ScoreTeam1;
        private System.Windows.Forms.TextBox ScoreTeam11;
        private System.Windows.Forms.TextBox ScoreTeam2;
        private System.Windows.Forms.TextBox ScoreTeam111;
        private System.Windows.Forms.TextBox ScoreTeam21;
        private System.Windows.Forms.TextBox ScoreTeam3;
        private System.Windows.Forms.TextBox ScoreTeam1111;
        private System.Windows.Forms.TextBox ScoreTeam211;
        private System.Windows.Forms.TextBox ScoreTeam22;
        private System.Windows.Forms.TextBox ScoreTeam31;
        private System.Windows.Forms.TextBox ScoreTeam4;
        private System.Windows.Forms.ToolStripMenuItem exportToolStripMenuItem;
        private System.Windows.Forms.Button ComputeScore;
        private System.Windows.Forms.ToolStripMenuItem saveAsToolStripMenuItem;
        private System.Windows.Forms.TextBox ScoreTeam0;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.TabControl tabControl1;
        private System.Windows.Forms.TabPage tabPage1;
        private System.Windows.Forms.TabPage tabPage2;
        private System.Windows.Forms.Button MoveDownSearchPass;
        private System.Windows.Forms.Button MoveUpSearchPass;
        private System.Windows.Forms.Button DeleteSearchPass;
        private System.Windows.Forms.Button NewSearchPass;
        private System.Windows.Forms.ListBox SearchPassList;
        private System.Windows.Forms.TextBox SkillRangePassEdit;
        private System.Windows.Forms.TextBox ExpRangePassEdit;
        private System.Windows.Forms.CheckBox VersionPassCheck;
        private System.Windows.Forms.CheckBox TeamSelectPassCheck;
        private System.Windows.Forms.CheckBox SkillPassCheck;
        private System.Windows.Forms.CheckBox PartyScorePassCheck;
        private System.Windows.Forms.CheckBox MapPassCheck;
        private System.Windows.Forms.CheckBox LanguagePassCheck;
        private System.Windows.Forms.CheckBox ExpPassCheck;
        private System.Windows.Forms.CheckBox DifficultyPassCheck;
        private System.Windows.Forms.Label lable;
        private System.Windows.Forms.Label label21;
    }
}

